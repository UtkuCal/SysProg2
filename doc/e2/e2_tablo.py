#!/usr/bin/env python3
"""
Burak - E2 tablosu ve grafik ureticisi.

Girdi:
    doc/e2/summary.csv

Ciktilar:
    doc/e2/table.md
    doc/e2/fig_traversal.svg

Kullanim:
    python3 doc/e2/e2_tablo.py

Yalnizca Python standart kutuphanesi kullanilir.
"""

import csv
import math
import sys
from html import escape
from pathlib import Path

HERE = Path(__file__).resolve().parent
COUNTS = (100, 1000, 10000)
DEPTHS = (1, 5, 10)

COLORS = {
    1: "#0072B2",
    5: "#D55E00",
    10: "#009E73",
}


def load_results():
    """Ozet verileri okur ve beklenen deney durumlarini kontrol eder."""
    path = HERE / "summary.csv"

    if not path.is_file():
        sys.exit(f"Hata: {path} bulunamadi.")

    with path.open(newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))

    expected_cases = {
        f"n{count}_d{depth}"
        for count in COUNTS
        for depth in DEPTHS
    }
    expected_cases.add("n1000_d5_permission")

    if len(rows) != 10:
        sys.exit("Hata: summary.csv tam 10 durum icermeli.")

    if {row["case"] for row in rows} != expected_cases:
        sys.exit("Hata: deney durumlari eksik veya tekrarlanmis.")

    for row in rows:
        case = row["case"]

        if int(row["repeats"]) != 3:
            sys.exit(f"Hata: {case} icin 3 tekrar gerekli.")

        if row["all_correct"] != "yes":
            sys.exit(f"Hata: {case} dogruluk kontrolunden gecmemis.")

        permission = case == "n1000_d5_permission"

        if row["permission_case"] != ("yes" if permission else "no"):
            sys.exit(f"Hata: {case} izin durumu tutarsiz.")

        expected_error = "1" if permission else "0"

        if row["errors_per_run"].split(";") != [expected_error] * 3:
            sys.exit(f"Hata: {case} hata sayilari beklenenden farkli.")

        low = float(row["min_real_s"])
        mean = float(row["mean_real_s"])
        high = float(row["max_real_s"])

        if not all(math.isfinite(value) for value in (low, mean, high)):
            sys.exit(f"Hata: {case} icin gecersiz sure.")

        if low < 0 or mean < low - 0.000001 or mean > high + 0.000001:
            sys.exit(f"Hata: {case} sure araligi tutarsiz.")

    return rows


def write_table(rows):
    """Tum durumlari, izin hatasi durumu dahil Table 2'ye yazar."""
    ordered = sorted(
        rows,
        key=lambda row: (
            row["permission_case"] == "yes",
            int(row["files"]),
            int(row["depth"]),
        ),
    )

    lines = [
        "**Table 2.** E2 traversal results "
        "(mean of three measured runs after one warm-up).",
        "",
        "| Files | Depth | Directories | Mean real (s) | Errors per run | Correct |",
        "|---:|---:|---:|---:|---:|:---:|",
    ]

    for row in ordered:
        files = row["files"]

        if row["permission_case"] == "yes":
            files += " (permission case)"

        error_count = row["errors_per_run"].split(";")[0]

        lines.append(
            f"| {files} | {row['depth']} | {row['directories']} | "
            f"{float(row['mean_real_s']):.6f} | {error_count} | yes |"
        )

    lines.extend([
        "",
        "Depth counts edges from the root; directory counts include the root.",
        "File and directory counts describe the complete fixture inventory.",
        "In the permission case, the deepest directory has mode 000. "
        "The reported partial size and the expected permission error "
        "both passed validation in all three runs.",
        "",
        "Fixtures were stored on tmpfs under /tmp; result files were "
        "stored on ext4. Wall time includes minishell startup, fork, "
        "the builtin command and shell exit.",
    ])

    (HERE / "table.md").write_text(
        "\n".join(lines) + "\n",
        encoding="utf-8",
    )


def svg_text(x, y, text, size=12, anchor="start", color="#222222"):
    """SVG icin kacislanmis bir metin etiketi olusturur."""
    return (
        f'<text x="{x:.2f}" y="{y:.2f}" '
        f'font-family="Arial, sans-serif" font-size="{size}" '
        f'text-anchor="{anchor}" fill="{color}">'
        f'{escape(str(text))}</text>'
    )


def marker(x, y, depth, color):
    """Serileri hem renk hem isaret bicimiyle ayirir."""
    if depth == 1:
        return (
            f'<circle cx="{x:.2f}" cy="{y:.2f}" r="4.5" '
            f'fill="{color}"/>'
        )

    if depth == 5:
        return (
            f'<rect x="{x - 4:.2f}" y="{y - 4:.2f}" '
            f'width="8" height="8" fill="{color}"/>'
        )

    return (
        f'<polygon points="{x:.2f},{y - 5:.2f} '
        f'{x - 5:.2f},{y + 4:.2f} '
        f'{x + 5:.2f},{y + 4:.2f}" fill="{color}"/>'
    )


def write_figure(rows):
    """Normal durumlari cizer; hata durumunu grafikten ayri tutar."""
    normal = {
        (int(row["files"]), int(row["depth"])): row
        for row in rows
        if row["permission_case"] == "no"
    }

    width = 800
    height = 470
    left = 85
    right = 45
    top = 95
    bottom = 115

    plot_width = width - left - right
    plot_height = height - top - bottom

    highest = max(float(row["max_real_s"]) for row in normal.values())
    ymax = max(0.01, math.ceil(highest * 1.1 / 0.01) * 0.01)

    def x(count):
        # 100, 1000 ve 10000 icin log10 eksen.
        fraction = (math.log10(count) - 2.0) / 2.0
        return left + 15 + fraction * (plot_width - 30)

    def y(seconds):
        return top + plot_height * (1.0 - seconds / ymax)

    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" '
        f'width="{width}" height="{height}" '
        f'viewBox="0 0 {width} {height}" role="img">',
        "<title>E2 traversal time versus regular-file count</title>",
        "<desc>Three depth series show mean wall time. "
        "Vertical bars show the minimum and maximum of three runs. "
        "File count uses a logarithmic axis.</desc>",
        f'<rect width="{width}" height="{height}" fill="white"/>',
        svg_text(
            25, 27,
            "E2: traversal wall time versus regular-file count",
            size=16,
        ),
    ]

    # Lejant.
    for index, depth in enumerate(DEPTHS):
        lx = left + index * 190
        color = COLORS[depth]
        out.append(marker(lx, 57, depth, color))
        out.append(svg_text(lx + 13, 61, f"Depth {depth}"))

    # Y ekseni ve yatay kilavuzlar.
    for index in range(6):
        value = ymax * index / 5
        yp = y(value)

        out.append(
            f'<line x1="{left}" y1="{yp:.2f}" '
            f'x2="{width - right}" y2="{yp:.2f}" '
            f'stroke="#dddddd"/>'
        )
        out.append(
            svg_text(left - 10, yp + 4, f"{value:.3f}", anchor="end")
        )

    # X ekseni etiketleri.
    for count in COUNTS:
        xp = x(count)
        out.append(
            f'<line x1="{xp:.2f}" y1="{top}" '
            f'x2="{xp:.2f}" y2="{top + plot_height}" '
            f'stroke="#eeeeee"/>'
        )
        out.append(
            svg_text(
                xp, top + plot_height + 24,
                str(count), anchor="middle",
            )
        )

    # Her derinlik icin bir seri.
    for depth in DEPTHS:
        color = COLORS[depth]
        points = []

        for count in COUNTS:
            row = normal[(count, depth)]
            xp = x(count)
            mean_y = y(float(row["mean_real_s"]))
            low_y = y(float(row["min_real_s"]))
            high_y = y(float(row["max_real_s"]))
            points.append((xp, mean_y))

            out.append(
                f'<path d="M {xp:.2f} {low_y:.2f} '
                f'V {high_y:.2f} '
                f'M {xp - 4:.2f} {low_y:.2f} H {xp + 4:.2f} '
                f'M {xp - 4:.2f} {high_y:.2f} H {xp + 4:.2f}" '
                f'stroke="{color}" stroke-width="1.5" '
                f'opacity="0.65" fill="none"/>'
            )

        coordinates = " ".join(
            f"{xp:.2f},{yp:.2f}" for xp, yp in points
        )
        out.append(
            f'<polyline points="{coordinates}" fill="none" '
            f'stroke="{color}" stroke-width="2"/>'
        )

        for xp, yp in points:
            out.append(marker(xp, yp, depth, color))

    out.append(
        svg_text(
            left + plot_width / 2,
            top + plot_height + 53,
            "Regular files (count, log10 scale)",
            anchor="middle",
        )
    )

    out.append(
        f'<text transform="translate(22 {top + plot_height / 2:.2f}) '
        f'rotate(-90)" font-family="Arial, sans-serif" '
        f'font-size="12" text-anchor="middle">'
        f'Wall time (s)</text>'
    )

    out.append(svg_text(
        left, height - 35,
        "Markers: mean of 3 runs; bars: minimum–maximum. "
        "One warm-up per case.",
        size=11,
    ))
    out.append(svg_text(
        left, height - 17,
        "tmpfs fixtures; minishell startup included. "
        "Permission case appears only in Table 2.",
        size=11,
    ))

    out.append("</svg>")

    (HERE / "fig_traversal.svg").write_text(
        "\n".join(out) + "\n",
        encoding="utf-8",
    )


def main():
    rows = load_results()
    write_table(rows)
    write_figure(rows)
    print(f"Uretildi: {HERE / 'table.md'}")
    print(f"Uretildi: {HERE / 'fig_traversal.svg'}")


if __name__ == "__main__":
    main()
