#!/usr/bin/env python3
"""E4 tablo ve grafik ureticisi (Sorumlu: Utku).

doc/e4/results.csv dosyasini (tests/run_bench.sh ciktisi) okur ve rapor icin
su dosyalari uretir (hepsi bu scriptin bulundugu dizine yazilir):

  table.md              Her yontem/tampon icin 1., 2., 3. olcum (real) ile
                        ortalama real, user ve sys sureleri (sartname 6.2).
  fig_all_methods.svg   10 durumun real suresi, log olcekli nokta grafigi;
                        nokta = ortalama, yatay cizgi = en kisa-en uzun olcum.
  fig_buffer_size.svg   B ve D yontemlerinde tampon boyutuna gore real sure.

Sadece Python standart kutuphanesi kullanilir.
Kullanim (proje kok dizininden):  python3 doc/e4/e4_tablo.py
"""

import csv
import math
import statistics
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
RESULTS = HERE / "results.csv"
ENVFILE = HERE / "ortam.txt"

# Durumlarin rapordaki sirasi ve adlari.
ORDER = [("A", 1), ("B", 128), ("B", 1024), ("B", 8192), ("B", 65536),
         ("C", 1), ("D", 128), ("D", 1024), ("D", 8192), ("D", 65536)]
METHOD_NAME = {"A": "read/write", "B": "read/write",
               "C": "fgetc/fputc", "D": "fread/fwrite"}

# Renkler (kategorik palet, 1. ve 2. sira): sistem cagrisi / stdio.
COLOR = {"A": "#257de0", "B": "#257de0", "C": "#f47230", "D": "#f47230"}
TEXT = "#191919"
TEXT2 = "#666666"
GRID = "#e5e5e5"
FONT = "font-family=\"Helvetica, Arial, sans-serif\""


def buf_label(method, size):
    if method in ("A", "C"):
        return "1 byte"
    if size >= 1024:
        return f"{size // 1024} KiB"
    return f"{size} B"


def case_label(method, size):
    return f"{method}: {METHOD_NAME[method]} - {buf_label(method, size)}"


def load():
    if not RESULTS.is_file():
        sys.exit(f"hata: {RESULTS} bulunamadi")
    runs = {}
    with RESULTS.open(newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            key = (row["yontem"], int(row["tampon"]))
            runs.setdefault(key, []).append(row)
    for key in ORDER:
        group = runs.get(key, [])
        if len(group) < 3:
            sys.exit(f"hata: {key} icin en az 3 olcum gerekli, {len(group)} var")
        if any(r["dogru"] != "evet" for r in group):
            sys.exit(f"hata: {key} icin hatali kopya var, tablo uretilmedi")
        group.sort(key=lambda r: int(r["tekrar"]))
    return runs


def source_size():
    if ENVFILE.is_file():
        for line in ENVFILE.read_text(encoding="utf-8").splitlines():
            if line.startswith("kaynak dosya:"):
                return line.split(":", 1)[1].split("(")[0].strip()
    return "unknown size"


def mean(group, field):
    return statistics.mean(float(r[field]) for r in group)


def write_table(runs):
    n = len(runs[ORDER[0]])
    head = (["Method / Buffer"] + [f"Run {i} (s)" for i in range(1, n + 1)]
            + ["Mean real (s)", "Mean user (s)", "Mean sys (s)", "Output correct"])
    lines = [
        f"E4 - Copy performance ({source_size()} source, real time of each run "
        f"and means of {n} runs; measured with bash time around "
        f"\"printf 'mycat_bench ...' | minishell\")",
        "",
        "| " + " | ".join(head) + " |",
        "|" + "|".join(["---"] + ["---:"] * (len(head) - 2) + [":---:"]) + "|",
    ]
    for key in ORDER:
        g = runs[key]
        cells = ([case_label(*key)] + [r["real_s"] for r in g]
                 + [f"{mean(g, 'real_s'):.3f}", f"{mean(g, 'user_s'):.3f}",
                    f"{mean(g, 'sys_s'):.3f}", f"yes ({len(g)}/{len(g)})"])
        lines.append("| " + " | ".join(cells) + " |")
    (HERE / "table.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


def svg_text(x, y, s, size=12, color=TEXT, anchor="start", weight="normal"):
    return (f'<text x="{x:.1f}" y="{y:.1f}" {FONT} font-size="{size}" '
            f'fill="{color}" text-anchor="{anchor}" font-weight="{weight}">{s}</text>')


def fmt_s(v):
    return f"{v:.3f} s" if v < 10 else f"{v:.1f} s"


def fig_all_methods(runs):
    w, left, right, top, row = 760, 230, 70, 56, 30
    h = top + row * len(ORDER) + 56
    lo, hi = -3, 2                       # 10^-3 s .. 10^2 s
    pw = w - left - right

    def x(v):
        return left + (math.log10(v) - lo) / (hi - lo) * pw

    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
           f'viewBox="0 0 {w} {h}">',
           f'<rect width="{w}" height="{h}" fill="#ffffff"/>',
           svg_text(20, 22, "Mean real time per copy method (log scale)", 14,
                    weight="bold"),
           svg_text(20, 40, "dot = mean of runs, line = shortest to longest run",
                    11, TEXT2)]
    bottom = top + row * len(ORDER)
    for p in range(lo, hi + 1):
        xp = x(10 ** p)
        out.append(f'<line x1="{xp:.1f}" y1="{top - 6}" x2="{xp:.1f}" '
                   f'y2="{bottom}" stroke="{GRID}" stroke-width="1"/>')
        label = {-3: "0.001", -2: "0.01", -1: "0.1", 0: "1", 1: "10", 2: "100"}[p]
        out.append(svg_text(xp, bottom + 16, label, 11, TEXT2, "middle"))
    out.append(svg_text(left + pw / 2, bottom + 38,
                        "Real time (s), log scale", 12, TEXT, "middle"))
    for i, key in enumerate(ORDER):
        g = runs[key]
        vals = [float(r["real_s"]) for r in g]
        m = statistics.mean(vals)
        yc = top + row * i + row / 2
        c = COLOR[key[0]]
        out.append(svg_text(left - 12, yc + 4, case_label(*key), 12, TEXT, "end"))
        out.append(f'<line x1="{x(min(vals)):.1f}" y1="{yc:.1f}" '
                   f'x2="{x(max(vals)):.1f}" y2="{yc:.1f}" stroke="{c}" '
                   f'stroke-width="2" stroke-linecap="round"/>')
        out.append(f'<circle cx="{x(m):.1f}" cy="{yc:.1f}" r="5" fill="{c}" '
                   f'stroke="#ffffff" stroke-width="2"/>')
        out.append(svg_text(x(max(vals)) + 10, yc + 4, fmt_s(m), 11, TEXT2))
    # Lejant: baslik satirinin sagi (eksen basligiyla cakismasin).
    lx = w - right - 250
    for j, (name, c) in enumerate([("system calls (A, B)", COLOR["A"]),
                                   ("stdio (C, D)", COLOR["C"])]):
        cx = lx + j * 140
        out.append(f'<circle cx="{cx}" cy="18" r="5" fill="{c}"/>')
        out.append(svg_text(cx + 10, 22, name, 11, TEXT))
    out.append("</svg>")
    (HERE / "fig_all_methods.svg").write_text("\n".join(out) + "\n",
                                               encoding="utf-8")


def fig_buffer_size(runs):
    w, h, left, right, top, bottom = 760, 420, 80, 40, 56, 70
    sizes = [128, 1024, 8192, 65536]
    pw, ph = w - left - right, h - top - bottom
    ymax = 0.35

    def x(s):
        return left + (math.log2(s) - 7) / (16 - 7) * pw

    def y(v):
        return top + ph - v / ymax * ph

    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
           f'viewBox="0 0 {w} {h}">',
           f'<rect width="{w}" height="{h}" fill="#ffffff"/>',
           svg_text(left, 22, "Mean real time vs. buffer size (methods B and D)",
                    14, weight="bold"),
           svg_text(left, 40, "dot = mean of runs, vertical line = shortest to "
                    "longest run", 11, TEXT2)]
    for k in range(0, 8):
        v = k * 0.05
        out.append(f'<line x1="{left}" y1="{y(v):.1f}" x2="{w - right}" '
                   f'y2="{y(v):.1f}" stroke="{GRID}" stroke-width="1"/>')
        out.append(svg_text(left - 8, y(v) + 4, f"{v:.2f}", 11, TEXT2, "end"))
    for s in sizes:
        out.append(svg_text(x(s), top + ph + 18, buf_label("B", s), 11, TEXT2,
                            "middle"))
    out.append(svg_text(left + pw / 2, h - 24,
                        "Buffer size (bytes, log2 scale)", 12, TEXT, "middle"))
    out.append(f'<text transform="translate(22 {top + ph / 2:.1f}) rotate(-90)" '
               f'{FONT} font-size="12" fill="{TEXT}" text-anchor="middle">'
               f'Real time (s)</text>')
    means = {(mt, s): mean(runs[(mt, s)], "real_s")
             for mt in ("B", "D") for s in sizes}
    for method, name in (("B", "B: read/write"), ("D", "D: fread/fwrite")):
        c = COLOR[method]
        other = "D" if method == "B" else "B"
        pts = []
        for s in sizes:
            vals = [float(r["real_s"]) for r in runs[(method, s)]]
            m = statistics.mean(vals)
            pts.append((x(s), y(m)))
            out.append(f'<line x1="{x(s):.1f}" y1="{y(min(vals)):.1f}" '
                       f'x2="{x(s):.1f}" y2="{y(max(vals)):.1f}" stroke="{c}" '
                       f'stroke-width="2" stroke-linecap="round" opacity="0.5"/>')
        d = " ".join(f"{px:.1f},{py:.1f}" for px, py in pts)
        out.append(f'<polyline points="{d}" fill="none" stroke="{c}" '
                   f'stroke-width="2"/>')
        for px, py in pts:
            out.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="5" fill="{c}" '
                       f'stroke="#ffffff" stroke-width="2"/>')
        # Seri adi: ilk iki nokta arasindaki dogru parcasinin ortasinda;
        # B dik indigi icin sagina, D yatay gittigi icin ustune yazilir.
        mx = (pts[0][0] + pts[1][0]) / 2
        my = (pts[0][1] + pts[1][1]) / 2
        if method == "B":
            out.append(svg_text(mx + 14, my, name, 12, TEXT))
        else:
            out.append(svg_text(mx, my - 14, name, 12, TEXT, "middle"))
        # Deger etiketi: ayni x'te ustteki serinin etiketi ustte, alttakinin
        # etiketi altta (iki seri kesistiginde karismasin).
        for (px, py), s in zip(pts, sizes):
            m = means[(method, s)]
            dy = -10 if m >= means[(other, s)] else 18
            out.append(svg_text(px + 8, py + dy, f"{m:.3f}", 10, TEXT2))
    out.append("</svg>")
    (HERE / "fig_buffer_size.svg").write_text("\n".join(out) + "\n",
                                               encoding="utf-8")


def main():
    runs = load()
    write_table(runs)
    fig_all_methods(runs)
    fig_buffer_size(runs)
    print(f"Uretildi: {HERE / 'table.md'}")
    print(f"          {HERE / 'fig_all_methods.svg'}")
    print(f"          {HERE / 'fig_buffer_size.svg'}")


if __name__ == "__main__":
    main()
