#!/usr/bin/env python3
# Rapor bolumlerini [x.y] etiketlerine gore birlestirir ve doc/Project_Report.pdf uretir.
# Gerekenler: pandoc (>= 3) ve Chrome/Chromium (headless PDF ciktisi icin).
# Kullanim: python3 doc/report/tools/build_report.py  (depo kokunden ya da herhangi bir yerden)
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPORT = Path(__file__).resolve().parent.parent          # doc/report
OUT_PDF = REPORT.parent / "Project_Report.pdf"           # doc/Project_Report.pdf
PARTS = ["00_front.md", "10_shell.md", "20_dir.md", "30_fileops.md", "90_end.md"]
PARENT = {4: "Design decisions", 5: "Experimental method", 6: "Results", 7: "Discussion"}
HEAD = re.compile(r"^## \[(\d+)(?:\.(\d+))?\] (.+)$")

CSS = """
@page { size: A4; margin: 18mm 18mm 18mm 18mm;
        @bottom-center { content: counter(page) " / " counter(pages);
                         font: 9pt "Liberation Serif", "Times New Roman", serif; color: #444; } }
html { font: 11pt/1.32 "Liberation Serif", "Times New Roman", serif; color: #111; }
body { margin: 0; }
h1 { font-size: 18pt; text-align: center; margin: 0 0 8pt; }
h2 { font-size: 13.5pt; margin: 14pt 0 4pt; break-after: avoid; }
h3 { font-size: 11.5pt; margin: 10pt 0 3pt; break-after: avoid; }
p { margin: 0 0 6pt; text-align: justify; hyphens: auto; }
ul { margin: 0 0 6pt; padding-left: 16pt; }
li { margin: 0 0 2pt; text-align: justify; }
code { font-family: "Liberation Mono", "DejaVu Sans Mono", monospace; font-size: 0.86em; hyphens: none; }
table { border-collapse: collapse; margin: 2pt auto 8pt; font-size: 9pt; line-height: 1.2;
        width: auto !important; }
col { width: auto !important; }
.keep { break-inside: avoid; }
.keep > p:first-child { margin-bottom: 3pt; }
th, td { border-top: 0.6pt solid #999; border-bottom: 0.6pt solid #999; padding: 2pt 5pt; }
th { background: #eee; }
table code { font-size: 0.9em; }
p:has(> img) { text-align: center; margin: 4pt 0 2pt; break-after: avoid; }
img { max-width: 100%; max-height: 76mm; }
.cover { text-align: center; break-after: page; padding-top: 70mm; }
.cover p { text-align: center; margin: 0 0 6pt; }
.cover table { margin-top: 6pt; }
.cover th, .cover td { font-size: 10pt; }
"""


def strip_comments(text):
    return re.sub(r"<!--.*?-->\s*", "", text, flags=re.S)


def split_sections(text):
    """Metni (anahtar, baslik, govde) bolumlerine ayirir; ilk etiketten oncesi kapaktir."""
    cover, sections, cur = [], [], None
    for line in text.splitlines():
        m = HEAD.match(line)
        if m:
            cur = [(int(m.group(1)), int(m.group(2) or 0)), m.group(3), []]
            sections.append(cur)
        elif cur is None:
            cover.append(line)
        else:
            cur[2].append(line)
    return cover, sections


def cover_block(lines):
    # Kapaktaki ardisik bilgi satirlari tek paragrafa karismasin: satir sonu ekle.
    out = []
    for i, line in enumerate(lines):
        nxt = lines[i + 1] if i + 1 < len(lines) else ""
        plain = line.strip() and not line.startswith(("#", "|"))
        if plain and nxt.strip() and not nxt.startswith(("#", "|")):
            line += "\\"
        out.append(line)
    return '::: cover\n' + "\n".join(out).strip() + "\n:::\n"


CAPTION = re.compile(r"^\*\*(Table|Figure) \d+\.\*\*")


def keep_together(body):
    """Tablo basligini tabloyla, sekli basligiyla ayni sayfada tutar (::: keep)."""
    out, i = [], 0
    while i < len(body):
        line = body[i]
        if CAPTION.match(line) and line.startswith("**Table") and i + 2 < len(body) \
                and body[i + 2].startswith("|"):
            j = i + 2
            while j < len(body) and body[j].startswith("|"):
                j += 1
            out += ["::: keep"] + body[i:j] + [":::"]
            i = j
        elif line.startswith("![") and i + 2 < len(body) and CAPTION.match(body[i + 2]):
            j = i + 2
            while j < len(body) and body[j].strip():
                j += 1
            out += ["::: keep"] + body[i:j] + [":::"]
            i = j
        else:
            out.append(line)
            i += 1
    return out


def assemble():
    cover, sections = [], []
    for name in PARTS:
        c, s = split_sections(strip_comments((REPORT / name).read_text(encoding="utf-8")))
        if any(x.strip() for x in c):
            cover += c
        sections += s
    keys = [k for k, _, _ in sections]
    if len(keys) != len(set(keys)):
        sys.exit(f"Ayni bolum etiketi birden fazla: {keys}")
    sections.sort(key=lambda s: s[0])
    md, last_parent = [cover_block(cover)], None
    for (major, minor), title, body in sections:
        if minor == 0:
            md.append(f"## {major} {title}\n")
        else:
            if major != last_parent:
                md.append(f"## {major} {PARENT[major]}\n")
            head, sep, sub = title.partition(": ")
            sub = sub if sep and head == PARENT[major] else title
            md.append(f"### {major}.{minor} {sub[0].upper() + sub[1:]}\n")
        last_parent = major
        md.append("\n".join(keep_together(body)).strip() + "\n")
    return "\n".join(md)


def find_chrome():
    for name in (os.environ.get("CHROME"), "google-chrome", "chromium", "chromium-browser"):
        if name and shutil.which(name):
            return shutil.which(name)
    sys.exit("Chrome/Chromium bulunamadi (CHROME ortam degiskeni ile yol verilebilir).")


def main():
    if not shutil.which("pandoc"):
        sys.exit("pandoc bulunamadi.")
    chrome = find_chrome()
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "report.md").write_text(assemble(), encoding="utf-8")
        (tmp / "style.css").write_text(CSS, encoding="utf-8")
        subprocess.run(["pandoc", str(tmp / "report.md"), "-f", "markdown-implicit_figures",
                        "-t", "html5", "--standalone", "--embed-resources",
                        "--resource-path", str(REPORT), "--css", str(tmp / "style.css"),
                        "--metadata", "pagetitle=SWE-301 Project 2 Report", "--metadata", "lang=en",
                        "-o", str(tmp / "report.html")], check=True)
        subprocess.run([chrome, "--headless", "--no-sandbox", "--disable-gpu",
                        "--no-pdf-header-footer", "--disable-background-networking",
                        "--no-first-run", f"--print-to-pdf={OUT_PDF}",
                        (tmp / "report.html").as_uri()], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    pages = len(re.findall(rb"/Type\s*/Page[^s]", OUT_PDF.read_bytes()))
    print(f"Yazildi: {OUT_PDF.relative_to(REPORT.parent.parent)} ({pages} sayfa)")
    if pages > 10:
        sys.exit("UYARI: sartname kapak dahil en fazla 10 sayfa istiyor.")


if __name__ == "__main__":
    main()
