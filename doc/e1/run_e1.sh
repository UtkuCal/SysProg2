#!/usr/bin/env bash
# E1 - Yonlendirme sirasi ve dosya tanimlayicisi deneyi (RQ1, H4).
# ./minishell uzerinde 10 yonlendirme senaryosunu calistirir;
# doc/e1/ altina ortam.txt, results.csv, table.md ve raw/ ciktilarini yazar.
set -euo pipefail

export LC_ALL=C

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
SHELL_BIN="$ROOT/minishell"
OUT_DIR="$SCRIPT_DIR"
RAW_DIR="$OUT_DIR/raw"

if [ ! -x "$SHELL_BIN" ]; then
    echo "hata: $SHELL_BIN bulunamadi, once 'make' calistirin" >&2
    exit 1
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

mkdir -p "$RAW_DIR"
rm -f "$RAW_DIR"/*.txt

# --- Ortam bilgilerini kaydet ---
OS_NAME="unknown"
if [ -r /etc/os-release ]; then
    OS_NAME="$(awk -F= '/^PRETTY_NAME=/{gsub(/"/, "", $2); print $2; exit}' /etc/os-release)"
fi

CPU_NAME="$(lscpu 2>/dev/null | awk -F: '/Model name/{gsub(/^[ \t]+/, "", $2); print $2; exit}' || true)"
if [ -z "$CPU_NAME" ] || [ "$CPU_NAME" = "-" ]; then
    CPU_NAME="$(uname -m)"
fi

GIT_REV="$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo "unknown")"
BIN_HASH="$(sha256sum "$SHELL_BIN" | awk '{print $1}')"

cat > "$OUT_DIR/ortam.txt" << EOF
tarih: $(date '+%Y-%m-%d %H:%M:%S %Z')
isletim sistemi: $OS_NAME
cekirdek: $(uname -srmo)
cpu: $CPU_NAME
cekirdek sayisi: $(nproc 2>/dev/null || echo "unknown")
derleyici: $(gcc --version | head -n 1)
locale: LC_ALL=C
git commit: $GIT_REV
minishell sha256: $BIN_HASH
calistirma sekli: printf '<komut>\nexit\n' | ./minishell >raw_stdout.txt 2>raw_stderr.txt
EOF

# --- Yardimci fonksiyonlar ---
csv_escape() {
    local s="$1"
    s="${s//\"/\"\"}"
    printf '"%s"' "$s"
}

one_line() {
    local f="$1"
    if [ ! -e "$f" ]; then
        printf '%s' "(none)"
        return
    fi
    if [ ! -s "$f" ]; then
        printf '%s' "(empty)"
        return
    fi
    awk 'BEGIN{ORS=""} NR>1{printf " | "} {print}' "$f"
}

md_escape() {
    local s="$1"
    s="${s//|/\\|}"
    printf '%s' "$s"
}

# CSV ve Markdown tablo basliklari
cat > "$OUT_DIR/results.csv" << 'EOF'
senaryo,komut,stdout_hedefi,stderr_hedefi,ekran_stdout,ekran_stderr,dosya_adi,dosya_icerigi,dogru
EOF

cat > "$OUT_DIR/table.md" << 'EOF'
E1 - Effect of redirection operators and order on stdout and stderr targets (`LC_ALL=C`, same `minishell` binary and temporary directory per case)

| Case | Command | stdout target | stderr target | File contents | Verified |
|---|---|---|---|---|:---:|
EOF

pass_count=0
fail_count=0

run_case() {
    local id="$1"
    local cmd="$2"
    local setup_fn="$3"
    local check_fn="$4"
    local stdout_target="$5"
    local stderr_target="$6"
    local file_label="$7"
    local file_summary_fn="$8"

    local cdir="$WORK/$id"
    mkdir -p "$cdir"

    (
        cd "$cdir"
        "$setup_fn"
        printf '%s\nexit\n' "$cmd" | "$SHELL_BIN" > raw_stdout.txt 2> raw_stderr.txt || true
        sed 's/minishell\$ //g' raw_stdout.txt | sed '/^$/d' > clean_stdout.txt
    )

    local ok="no"
    if ( cd "$cdir" && "$check_fn" ); then
        ok="yes"
        pass_count=$((pass_count + 1))
    else
        fail_count=$((fail_count + 1))
    fi

    local screen_out screen_err file_contents
    screen_out="$(one_line "$cdir/clean_stdout.txt")"
    screen_err="$(one_line "$cdir/raw_stderr.txt")"
    file_contents="$(cd "$cdir" && "$file_summary_fn")"

    # Ham ciktilari kaydet
    {
        echo "=== CASE $id ==="
        echo "COMMAND: $cmd"
        echo "VERIFIED: $ok"
        echo "--- RAW STDOUT ---"
        cat "$cdir/raw_stdout.txt"
        echo ""
        echo "--- CLEAN STDOUT (prompt stripped) ---"
        cat "$cdir/clean_stdout.txt"
        echo "--- RAW STDERR ---"
        cat "$cdir/raw_stderr.txt"
        echo "--- FILE SUMMARY ($file_label) ---"
        echo "$file_contents"
    } > "$RAW_DIR/${id}.txt"

    # results.csv satiri
    printf '%s,%s,%s,%s,%s,%s,%s,%s,%s\n' \
        "$(csv_escape "$id")" \
        "$(csv_escape "$cmd")" \
        "$(csv_escape "$stdout_target")" \
        "$(csv_escape "$stderr_target")" \
        "$(csv_escape "$screen_out")" \
        "$(csv_escape "$screen_err")" \
        "$(csv_escape "$file_label")" \
        "$(csv_escape "$file_contents")" \
        "$(csv_escape "$ok")" >> "$OUT_DIR/results.csv"

    # table.md satiri
    printf '| %s | `%s` | %s | %s | %s | %s |\n' \
        "$id" \
        "$(md_escape "$cmd")" \
        "$(md_escape "$stdout_target")" \
        "$(md_escape "$stderr_target")" \
        "$(md_escape "$file_contents")" \
        "$ok" >> "$OUT_DIR/table.md"

    printf '%s (%s): %s\n' "$id" "$ok" "$cmd"
}

# --- Setup fonksiyonlari ---
setup_ls()       { touch var_dosya; }
setup_append()   { touch var_dosya; printf 'header\n' > out.txt; }
setup_none()     { :; }
setup_input()    { printf 'satir1\nsatir2\n' > input.txt; }

# --- Dosya ozeti fonksiyonlari ---
sum_none()       { printf '%s' "—"; }
sum_out()        { one_line out.txt; }
sum_err()        { one_line err.txt; }
sum_ab()         { printf 'a.txt: %s; b.txt: %s' "$(one_line a.txt)" "$(one_line b.txt)"; }
sum_out3()       { one_line out3.txt; }
sum_out9()       { one_line out9.txt; }

# --- Dogrulama fonksiyonlari ---
chk_s01() {
    grep -qx "var_dosya" clean_stdout.txt && grep -q "yok_dosya" raw_stderr.txt
}
chk_s02() {
    [ ! -s clean_stdout.txt ] && grep -q "yok_dosya" raw_stderr.txt &&
    grep -qx "var_dosya" out.txt && ! grep -q "yok_dosya" out.txt
}
chk_s03() {
    grep -qx "var_dosya" clean_stdout.txt && [ ! -s raw_stderr.txt ] &&
    grep -q "yok_dosya" err.txt && ! grep -q "var_dosya" err.txt
}
chk_s04() {
    [ ! -s clean_stdout.txt ] && [ ! -s raw_stderr.txt ] &&
    grep -qx "var_dosya" out.txt && grep -q "yok_dosya" out.txt
}
chk_s05() {
    grep -q "yok_dosya" clean_stdout.txt && ! grep -q "var_dosya" clean_stdout.txt &&
    [ ! -s raw_stderr.txt ] &&
    grep -qx "var_dosya" out.txt && ! grep -q "yok_dosya" out.txt
}
chk_s06() {
    [ ! -s clean_stdout.txt ] && [ ! -s raw_stderr.txt ] &&
    [ "$(head -n 1 out.txt)" = "header" ] &&
    grep -qx "var_dosya" out.txt && grep -q "yok_dosya" out.txt
}
chk_s07() {
    [ ! -s clean_stdout.txt ] && [ ! -s raw_stderr.txt ] &&
    [ -f a.txt ] && [ ! -s a.txt ] &&
    [ "$(cat b.txt)" = "merhaba" ]
}
chk_s08() {
    [ ! -s clean_stdout.txt ] && [ ! -s raw_stderr.txt ] &&
    [ "$(cat out3.txt)" = "merhaba" ]
}
chk_s09() {
    [ ! -s clean_stdout.txt ] && [ ! -s raw_stderr.txt ] &&
    [ "$(cat out9.txt)" = "dokuz" ]
}
chk_s10() {
    [ ! -s clean_stdout.txt ] && [ ! -s raw_stderr.txt ] &&
    cmp -s input.txt out.txt
}

# --- 10 senaryoyu calistir ---
run_case "S01" "ls var_dosya yok_dosya" \
    setup_ls chk_s01 "terminal (fd 1)" "terminal (fd 2)" "—" sum_none

run_case "S02" "ls var_dosya yok_dosya > out.txt" \
    setup_ls chk_s02 "out.txt" "terminal (fd 2)" "out.txt" sum_out

run_case "S03" "ls var_dosya yok_dosya 2> err.txt" \
    setup_ls chk_s03 "terminal (fd 1)" "err.txt" "err.txt" sum_err

run_case "S04" "ls var_dosya yok_dosya > out.txt 2>&1" \
    setup_ls chk_s04 "out.txt" "out.txt" "out.txt" sum_out

run_case "S05" "ls var_dosya yok_dosya 2>&1 > out.txt" \
    setup_ls chk_s05 "out.txt" "terminal (original fd 1)" "out.txt" sum_out

run_case "S06" "ls var_dosya yok_dosya >> out.txt 2>&1" \
    setup_append chk_s06 "out.txt (append)" "out.txt (append)" "out.txt" sum_out

run_case "S07" "echo merhaba > a.txt > b.txt" \
    setup_none chk_s07 "b.txt (a.txt empty)" "terminal (fd 2)" "a.txt, b.txt" sum_ab

run_case "S08" "sh -c 'echo merhaba >&3' 3> out3.txt" \
    setup_none chk_s08 "terminal (fd 1); fd 3 -> out3.txt" "terminal (fd 2)" "out3.txt" sum_out3

run_case "S09" "sh -c 'echo dokuz >&9' 9> out9.txt" \
    setup_none chk_s09 "terminal (fd 1); fd 9 -> out9.txt" "terminal (fd 2)" "out9.txt" sum_out9

run_case "S10" "cat < input.txt > out.txt" \
    setup_input chk_s10 "out.txt (stdin <- input.txt)" "terminal (fd 2)" "out.txt" sum_out

echo "----"
echo "E1 ozet: $pass_count PASS, $fail_count FAIL"
[ "$fail_count" -eq 0 ]
