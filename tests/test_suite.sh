#!/usr/bin/env bash
# Otomatik test betigi: gecici klasorde calisir, PASS/FAIL basar.
#
# Senaryolar tests/cases/ altindaki dosyalardadir ve dosya adi sirasiyla
# yuklenir (10_shell.sh, 20_dir.sh, 30_fileops.sh ...). Yeni test eklemek
# icin bu dosyaya degil, ilgili cases dosyasina yazin; boylece ayni dosyayi
# birden fazla kisi duzenlemez ve merge cakismasi olmaz.
#
# Cases dosyalarinda kullanilabilecekler:
#   ROOT       proje kok dizini        SHELL_BIN  minishell'in tam yolu
#   WORK       gecici calisma dizini (testler burada calisir, sonunda silinir)
#   run "satirlar"      minishell'e satirlari verir, stdout+stderr'i doner
#   check "ad" fonk     fonk 0 donerse PASS, degilse FAIL basar
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SHELL_BIN="$ROOT/minishell"

if [ ! -x "$SHELL_BIN" ]; then
    echo "hata: $SHELL_BIN bulunamadi, once 'make' calistirin" >&2
    exit 1
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK" || exit 1

pass=0; fail=0

# run "<minishell'e verilecek satirlar>"  -> minishell'i calistirir, stdout+stderr'i doner
run() { printf '%s\nexit\n' "$1" | "$SHELL_BIN" 2>&1; }

check() {   # check "senaryo adi" <komut...>
    local name="$1"; shift
    if "$@"; then echo "PASS: $name"; pass=$((pass+1))
    else          echo "FAIL: $name"; fail=$((fail+1)); fi
}

# --- 1. Dis komut calistirma ---
t1() { run "echo merhaba" | grep -q merhaba; }
check "1 - dis komut" t1

# --- 2. > ve >> ---
t2() { run "echo test > out.txt" > /dev/null; run "echo more >> out.txt" > /dev/null;
       [ "$(cat out.txt 2>/dev/null)" = "$(printf 'test\nmore')" ]; }
check "2 - > ve >>" t2

# --- 3-10: tests/cases/*.sh ---
for f in "$ROOT"/tests/cases/*.sh; do
    [ -e "$f" ] || continue          # klasor bossa atla
    # shellcheck source=/dev/null
    . "$f"
done

echo "----"
echo "Toplam: $pass PASS, $fail FAIL"
[ "$fail" -eq 0 ]
