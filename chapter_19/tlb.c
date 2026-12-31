// Build & run (from this folder, in a terminal):
//   gcc -O2 -o tlb tlb.c
//   taskset -c 12 ./tlb        # pin to one core; CPUs 8-15 are E-cores, 0-7 P-cores (i7-1260P)
//
// -O2 keeps idx in a register, so each timed iteration is a single load.
// -O0 (gcc's default, and what VS Code's build task uses) works too, but adds
// a store+reload of idx to the stack on every access (~1 ns), hiding small
// steps like the first-level TLB. The "sink" after the timed loop stops -O2
// from deleting the loop. Check: gcc -O2 -S tlb.c, then look between the two
// "call clock_gettime" lines in tlb.s for a loop with one movslq load.

#define _GNU_SOURCE          // must come before ALL #includes, needed for sched_setaffinity / CPU_SET
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/mman.h>

#include <unistd.h>

int main() {
    int PAGE_SIZE = sysconf(_SC_PAGESIZE); // bytes
    // 1024 * 2048 => 1e3 * 2 * 1e3 => 2 * 1e6 

    cpu_set_t mask;
    CPU_ZERO(&mask);                                // start with an empty set
    CPU_SET(12, &mask);                            // allow only this CPU (12 is an E-core for me)
    if (sched_setaffinity(0, sizeof(mask), &mask) == -1) {   // 0 = this process
        perror("sched_setaffinity");
        return 1;
    }
    printf("running on CPU %d\n", sched_getcpu());  // confirm it worked

    struct timespec start;
    struct timespec finish;
    
    printf("%d", sizeof(int));
    long long jump = PAGE_SIZE / sizeof(int);
    int TOTAL_TRIALS = 1e6;

    long long MAX_PAGES = 4096;

    size_t bytes = (size_t)MAX_PAGES * jump * sizeof(int);
    int *array = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    madvise(array, bytes, MADV_NOHUGEPAGE);   // force 4 KiB pages for this region

    for (int i = 0; i < MAX_PAGES * jump; i++) {
        array[i] = 0;
    }

    int ints_per_line = 64 / sizeof(int);   // 16 ints = one 64-byte cache line; used to spread accesses over L1 cache sets (see loop below)

    for (long long NUM_PAGES = 1; NUM_PAGES <= MAX_PAGES; NUM_PAGES *= 2) {

        // ---- Step 1: build the chain (not timed) ----
        // In each page we use one "slot" (one int). The slot of page p stores
        // the array index of the slot of page p+1; the last page points back
        // to page 0. Following the chain therefore visits pages 0, 1, ..., N-1,
        // 0, 1, ... exactly like a plain loop would, one distinct page per access.
        //
        // Where the slot sits inside each page (the offset):
        // Why not just use offset 0 of every page?
        //   The L1 data cache picks a "set" from address bits 6-11:
        //     set = (address / 64) % 64      (64-byte lines, 64 sets)
        //   Each set holds only 8 lines (E-cores) or 12 lines (P-cores).
        //   Stepping by exactly one page (4096 B = 64 lines * 64 sets) never
        //   changes bits 6-11, so every access would land in set 0. Beyond
        //   ~8-12 pages those lines would evict each other (conflict misses)
        //   and the slowdown would look like a TLB effect.
        //
        // Fix: in page p, touch the int at byte offset (p * 64) % 4096,
        //   i.e. int offset (p * ints_per_line) % jump.
        //   - Step of 64 B = exactly one cache line: the smallest step that
        //     moves to the next set (anything < 64 B stays in the same line,
        //     so in the same set).
        //   - Not 128 B / 256 B: an even number of lines skips sets forever
        //     (128 B uses only sets 0, 2, 4, ...), wasting half the cache.
        //     Any odd number of lines (64 B, 192 B, ...) visits all 64 sets.
        //   - "% jump" wraps the offset back to 0 every 64 pages, so each
        //     access stays inside its own page (still one distinct page per
        //     access, which is what the TLB test needs) and inside the array.
        //   Result: page 0 -> set 0, page 1 -> set 1, ..., page 63 -> set 63,
        //   page 64 -> set 0 again. Each set gets NUM_PAGES / 64 lines, so L1
        //   only overflows past 64 * 8 = 512 pages (768 on a P-core).
        //   The TLB is unaffected: it is looked up by page number, not offset.
        //
        //   Example (jump = 1024 ints per page, ints_per_line = 16):
        //     page |  page start    | offset (ints) | index | bytes into page
        //       0  |       0        |       0       |    0  |    0
        //       1  |    1024        |      16       | 1040  |   64
        //       2  |    2048        |      32       | 2080  |  128
        //      63  |   64512        |    1008       | 65520 | 4032
        //      64  |   65536        |       0       | 65536 |    0 (wraps)
        for (long long page = 0; page < NUM_PAGES; page++) {
            long long next = (page + 1) % NUM_PAGES;                    // last page wraps to page 0
            int index      = page * jump + (page * ints_per_line) % jump; // this page's slot
            int next_index = next * jump + (next * ints_per_line) % jump; // next page's slot
            array[index] = next_index;
        }

        // ---- Step 2: follow the chain (timed) ----
        // idx = array[idx]: the address of the next access is the value we are
        // loading right now, so the CPU cannot start access k+1 until access k
        // (including any TLB miss + page walk) has fully finished. Accesses can't
        // overlap, so every TLB miss shows up in the time, on P-cores too. It also
        // keeps the divisions/modulos above out of the timed loop, and the hardware
        // prefetcher can't run ahead because it can't know the next address.
        int idx = 0;                                                    // start at page 0's slot
        clock_gettime(CLOCK_REALTIME, &start);
        for (int trial = 0; trial < TOTAL_TRIALS; trial++) {
            for (long long page = 0; page < NUM_PAGES; page++) {
                idx = array[idx];
            }
        }
        clock_gettime(CLOCK_REALTIME, &finish);

        volatile int sink = idx;   // use the result so an optimizing compiler can't delete the loop
        (void)sink;

        long long nanoseconds_passed = 
            (finish.tv_sec - start.tv_sec) * 1000000000LL + (finish.tv_nsec - start.tv_nsec);
        double average = (double)nanoseconds_passed / (TOTAL_TRIALS * NUM_PAGES);
        printf("Average nanoseconds for %d NUM_PAGES: %15.12lf \n", NUM_PAGES, average);
    }
    munmap(array, bytes);                      // instead of free()
    return 0;
}

// say page is 4096 bytes
// num pages = ??
// jump  = page size / size of int => jump = how many ints fit into one page
// so the loop goes across each page from page 0 (assuming beginning of the array is in page 0) 
// up to page NUM_PAGES 