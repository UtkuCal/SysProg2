# Figure 1: mimari diyagrami (SVG) uretir -> doc/report/fig_architecture.svg. Sadece standart kutuphane.
W, H = 760, 470
TEXT, TEXT2, LINE = "#191919", "#666666", "#8a8a8a"
BLUE, ORANGE, GRAY = "#257de0", "#f47230", "#e9e9e9"
F = 'font-family="Helvetica, Arial, sans-serif"'
o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">',
     f'<rect width="{W}" height="{H}" fill="#ffffff"/>',
     '<defs><marker id="a" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">'
     f'<path d="M0,0 L8,4 L0,8 z" fill="{LINE}"/></marker></defs>']
def box(x, y, w, h, title, sub, owner, color):
    o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="6" fill="#ffffff" stroke="{color}" stroke-width="2"/>')
    o.append(f'<text x="{x+w/2}" y="{y+20}" {F} font-size="13" font-weight="bold" fill="{TEXT}" text-anchor="middle">{title}</text>')
    for i, s in enumerate(sub):
        o.append(f'<text x="{x+w/2}" y="{y+38+i*15}" {F} font-size="11" fill="{TEXT2}" text-anchor="middle">{s}</text>')
    if owner:
        o.append(f'<text x="{x+w/2}" y="{y+h-8}" {F} font-size="10" fill="{color}" text-anchor="middle">{owner}</text>')
def arrow(x1, y1, x2, y2, label=None, lx=None, ly=None):
    o.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{LINE}" stroke-width="1.5" marker-end="url(#a)"/>')
    if label:
        o.append(f'<text x="{lx}" y="{ly}" {F} font-size="11" fill="{TEXT2}" text-anchor="middle">{label}</text>')
# Satir 1 (ebeveyn surec)
box(20, 20, 150, 86, "main.c", ["interactive loop"], "shared", GRAY.replace("e9","99"))
box(230, 20, 300, 86, "shell.c", ["read line, tokenize (quotes),", "split redirections, fork / waitpid"], "Student 1 (Ahmet)", BLUE)
arrow(170, 63, 228, 63)
box(590, 20, 150, 86, "parent", ["waitpid(child)", "next prompt"], "", GRAY.replace("e9","99"))
arrow(530, 63, 588, 63, "parent", 559, 56)
# builtin aramasi fork'tan once, ebeveynde yapilir
box(20, 124, 190, 86, "builtins.c", ["builtin_lookup(argv[0])", "before fork()"], "shared", GRAY.replace("e9","99"))
arrow(260, 106, 190, 126, "lookup", 245, 128)
# Cocuk surec
o.append(f'<rect x="20" y="222" width="720" height="236" rx="8" fill="#fafafa" stroke="{GRAY}" stroke-width="1.5"/>')
o.append(f'<text x="34" y="242" {F} font-size="12" font-weight="bold" fill="{TEXT}">child process</text>')
arrow(380, 106, 380, 256, "child", 403, 180)
box(230, 258, 300, 66, "redirection.c", ["open + dup2 + close, left to right"], "Student 1 (Ahmet)", BLUE)
arrow(300, 324, 135, 372, "builtin found", 196, 342)
arrow(380, 324, 380, 372)
arrow(460, 324, 625, 372, "not a builtin", 572, 342)
box(40, 374, 190, 70, "dir_manager.c", ["myls -F, mydu [-n]"], "Student 2 (Burak)", ORANGE)
box(285, 374, 190, 70, "file_ops.c", ["links, chmod, umask, mycat_bench"], "Student 3 (Utku)", "#2a9d5c")
box(530, 374, 190, 70, "execvp()", ["external command"], "", GRAY.replace("e9","99"))
o.append("</svg>")
open(__import__("pathlib").Path(__file__).resolve().parent.parent / "fig_architecture.svg", "w").write("\n".join(o) + "\n")
