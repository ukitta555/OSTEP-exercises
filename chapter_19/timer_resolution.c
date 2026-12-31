// Chapter 19 HW, question 1: how precise is the timer, and how long must
// a measured interval be for the timer's error not to matter?
//
// Build & run:
//   gcc -O2 -o timer_resolution timer_resolution.c
//   ./timer_resolution
//
// Two ways to look at it:
//   1) clock_getres(): what the OS *claims* the clock's unit is. On Linux this
//      usually says 1 ns, but that is only the unit the value is reported in,
//      not how precisely you can actually measure.
//   2) Back-to-back calls: read the clock N times in a row and look at the
//      differences between consecutive readings.
//        - If the clock only "ticks" every X ns, most differences are 0 and the
//          non-zero ones are about X  -> X is the resolution.
//        - If it never returns the same value twice, the smallest difference is
//          the cost of one clock_gettime() call -> that is the best precision
//          you can get, since you can't measure anything shorter than the time
//          it takes to read the clock.

#include <stdio.h>
#include <time.h>

#define N 1000000

static long long to_ns(struct timespec t) {
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}

static void measure(clockid_t clock, const char *name) {
    struct timespec res;
    clock_getres(clock, &res);

    struct timespec prev, now;
    long long min_nonzero = -1, zeros = 0, total = 0;

    clock_gettime(clock, &prev);
    for (int i = 0; i < N; i++) {
        clock_gettime(clock, &now);
        long long d = to_ns(now) - to_ns(prev);
        if (d == 0) {
            zeros++;                                   // clock hadn't ticked yet
        } else if (min_nonzero < 0 || d < min_nonzero) {
            min_nonzero = d;
        }
        total += d;
        prev = now;
    }

    double avg = (double)total / N;
    printf("%s\n", name);
    printf("  clock_getres() claims:               %ld ns\n", res.tv_nsec);
    printf("  back-to-back calls, average gap:     %.1f ns\n", avg);
    printf("  back-to-back calls, smallest gap:    %lld ns\n", min_nonzero);
    printf("  calls that returned the same value:  %lld of %d\n", zeros, N);
    // To keep the timer's error under 1%, the measured interval must be at
    // least ~100x the timer's precision.
    printf("  => interval needed for <1%% error:    ~%.0f ns (%.1f us)\n\n", 100 * avg, 100 * avg / 1000);
}

int main(void) {
    measure(CLOCK_REALTIME,  "CLOCK_REALTIME  (what tlb.c uses)");
    measure(CLOCK_MONOTONIC, "CLOCK_MONOTONIC (never jumps if the system time is changed)");
    return 0;
}
