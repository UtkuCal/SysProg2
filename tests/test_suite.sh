#!/usr/bin/env bash
# Otomatik test betigi: gecici klasorde calisir, PASS/FAIL basar.
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SHELL_BIN="$ROOT/minishell"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK" || exit 1

pass=0; fail=0

# run "<minishell'e verilecek satirlar>"  -> minishell'i calistirir, stdout'u doner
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
t2() { run "echo test > out.txt"; run "echo more >> out.txt";
       [ "$(cat out.txt 2>/dev/null)" = "$(printf 'test\nmore')" ]; }
check "2 - > ve >>" t2

# TODO: 3-10 numarali senaryolar (sartname 7.1)

echo "----"
echo "Toplam: $pass PASS, $fail FAIL"
[ "$fail" -eq 0 ]
