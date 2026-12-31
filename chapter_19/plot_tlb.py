#!/usr/bin/env python3
"""Chapter 19 HW, question 4: graph tlb.c's output.

Usage:
    ./tlb > results_ecore.txt                  # tlb.c pins itself to CPU 12 (E-core)
    (change CPU_SET to 2, rebuild, run)  > results_pcore.txt
    python3 plot_tlb.py results_ecore.txt results_pcore.txt   -> tlb_results.svg

Writes a plain SVG (no matplotlib needed): pages on a log2 x-axis,
average ns per access on a linear y-axis, one line per core type,
with the hardware limits marked.
"""
import math
import re
import sys

LINE_RE = re.compile(r"Average nanoseconds for (\d+) NUM_PAGES:\s*([\d.]+)")


def read_results(path):
    points = []
    with open(path) as f:
        for line in f:
            m = LINE_RE.search(line)
            if m:
                points.append((int(m.group(1)), float(m.group(2))))
    return points


# ---- layout ----
W, H = 820, 470
LEFT, RIGHT, TOP, BOTTOM = 64, 96, 96, 56
PW, PH = W - LEFT - RIGHT, H - TOP - BOTTOM
X_MAX_LOG = 12                      # 2^12 = 4096 pages


def x_of(pages):
    return LEFT + PW * math.log2(pages) / X_MAX_LOG


def make_svg(series, y_max):
    def y_of(ns):
        return TOP + PH * (1 - ns / y_max)

    out = []
    add = out.append
    add(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" '
        f'font-family="system-ui, -apple-system, Segoe UI, sans-serif" role="img" '
        f'aria-label="Average time per memory access versus number of pages touched, E-core and P-core">')
    # Plain colour values (no CSS variables): many SVG viewers don't support them.
    # The dark-mode block only applies in browsers; other viewers show light mode.
    add("""<style>
  .bg { fill: #ffffff; }
  .title { fill: #191919; font-size: 17px; font-weight: 600; }
  .sub, .tick, .axis-title, .legend, .note { fill: #666666; font-size: 12px; }
  .tick { font-variant-numeric: tabular-nums; }
  .lbl { fill: #191919; font-size: 12px; font-weight: 600; }
  .grid { stroke: #e7e7e7; stroke-width: 1; }
  .axis { stroke: #c2c2c2; stroke-width: 1; }
  .ref { stroke: #666666; stroke-width: 1; stroke-dasharray: 3 4; opacity: .7; }
  .s1 { stroke: #257de0; } .s2 { stroke: #f47230; }
  .f1 { fill: #257de0; }   .f2 { fill: #f47230; }
  .line { fill: none; stroke-width: 2; stroke-linejoin: round; stroke-linecap: round; }
  .dot { stroke: #ffffff; stroke-width: 2; }
  @media (prefers-color-scheme: dark) {
    .bg { fill: #191919; }
    .title, .lbl { fill: #efefef; }
    .sub, .tick, .axis-title, .legend, .note { fill: #9c9c9c; }
    .grid { stroke: #303030; } .axis { stroke: #474747; } .ref { stroke: #9c9c9c; }
    .s1 { stroke: #338ced; } .s2 { stroke: #e76624; }
    .f1 { fill: #338ced; }   .f2 { fill: #e76624; }
    .dot { stroke: #191919; }
  }
</style>""")
    add(f'<rect class="bg" width="{W}" height="{H}"/>')

    # title + subtitle
    add(f'<text class="title" x="{LEFT}" y="28">Time per memory access vs. pages touched</text>')
    add(f'<text class="sub" x="{LEFT}" y="48">tlb.c, pointer chasing, 4 KiB pages, gcc -O2, '
        f'1e6 trials per point, i7-1260P</text>')

    # legend (always present for >= 2 series)
    lx = LEFT
    for cls, name in (("1", "E-core (CPU 12)"), ("2", "P-core (CPU 2)")):
        add(f'<line class="line s{cls}" x1="{lx}" y1="70" x2="{lx + 18}" y2="70"/>')
        add(f'<circle class="dot f{cls}" cx="{lx + 9}" cy="70" r="4.5"/>')
        add(f'<text class="legend" x="{lx + 26}" y="74">{name}</text>')
        lx += 150

    # y grid + ticks
    step = 2 if y_max <= 20 else 5
    v = 0
    while v <= y_max + 1e-9:
        y = y_of(v)
        add(f'<line class="{"axis" if v == 0 else "grid"}" x1="{LEFT}" y1="{y:.1f}" x2="{LEFT + PW}" y2="{y:.1f}"/>')
        add(f'<text class="tick" x="{LEFT - 8}" y="{y + 4:.1f}" text-anchor="end">{v:g}</text>')
        v += step
    add(f'<text class="axis-title" transform="translate(18 {TOP + PH / 2}) rotate(-90)" '
        f'text-anchor="middle">ns per access</text>')

    # x ticks (powers of two)
    for e in range(0, X_MAX_LOG + 1):
        x = x_of(2 ** e)
        add(f'<line class="axis" x1="{x:.1f}" y1="{TOP + PH}" x2="{x:.1f}" y2="{TOP + PH + 5}"/>')
        add(f'<text class="tick" x="{x:.1f}" y="{TOP + PH + 20}" text-anchor="middle">{2 ** e}</text>')
    add(f'<text class="axis-title" x="{LEFT + PW / 2}" y="{H - 12}" text-anchor="middle">'
        f'pages touched (log scale)</text>')

    # hardware limits (lines drawn at the E-core value; E = E-core, P = P-core)
    refs = [
        (48, "L1 TLB full", "E 48 / P 64 entries"),
        (512, "L1 cache full", "E 512 / P 768 lines"),
        (2048, "L2 TLB full", "2048 entries"),
    ]
    for pages, name, detail in refs:
        x = x_of(pages)
        add(f'<line class="ref" x1="{x:.1f}" y1="{TOP - 6}" x2="{x:.1f}" y2="{TOP + PH}"/>')
        add(f'<text class="note" x="{x - 5:.1f}" y="{TOP + 8}" text-anchor="end">{name}</text>')
        add(f'<text class="note" x="{x - 5:.1f}" y="{TOP + 23}" text-anchor="end">{detail}</text>')

    # series
    for cls, name, pts in series:
        path = " ".join(f'{"M" if i == 0 else "L"}{x_of(p):.1f},{y_of(ns):.1f}' for i, (p, ns) in enumerate(pts))
        add(f'<path class="line s{cls}" d="{path}"/>')
        for p, ns in pts:
            add(f'<circle class="dot f{cls}" cx="{x_of(p):.1f}" cy="{y_of(ns):.1f}" r="4.5">'
                f'<title>{name}: {p} pages, {ns:.2f} ns per access</title></circle>')
        # direct label at the line end
        p, ns = pts[-1]
        add(f'<text class="lbl" x="{x_of(p) + 10:.1f}" y="{y_of(ns) + 4:.1f}">{name} {ns:.1f} ns</text>')

    add("</svg>")
    return "\n".join(out)


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: plot_tlb.py results_ecore.txt results_pcore.txt")
    e = read_results(sys.argv[1])
    p = read_results(sys.argv[2])
    top = max(ns for _, ns in e + p)
    y_max = math.ceil(top / 2) * 2 + 2 if top <= 18 else math.ceil(top / 5) * 5
    svg = make_svg([("1", "E-core", e), ("2", "P-core", p)], y_max)
    with open("tlb_results.svg", "w") as f:
        f.write(svg)
    print("wrote tlb_results.svg")
    print(f"{'pages':>6} {'E-core ns':>10} {'P-core ns':>10}")
    for (n, a), (_, b) in zip(e, p):
        print(f"{n:>6} {a:>10.2f} {b:>10.2f}")


if __name__ == "__main__":
    main()
