#!/usr/bin/env bash
# Utku: dosya islemleri ve benchmark testleri (sartname 7.1, senaryo 8-10).
# tests/test_suite.sh tarafindan yuklenir.
#
# Not: run'in ciktisinda "minishell$ " prompt'lari da bulundugu icin
# komut ciktilari minishell'in kendi > yonlendirmesiyle dosyaya alinip
# oradan kontrol ediliyor.

# --- 8a. mylink, mysymlink, myreadlink ---
t8a() (
    mkdir t8a && cd t8a || return 1
    echo veri > a.txt

    run "mylink a.txt b.txt" > /dev/null
    if [ "$(stat -c %i a.txt)" != "$(stat -c %i b.txt 2>/dev/null)" ] ||
       [ "$(stat -c %h a.txt)" != 2 ]; then
        echo "mylink: b.txt, a.txt ile ayni inode'u paylasmiyor"
        return 1
    fi

    run "mysymlink a.txt kisa" > /dev/null
    if [ ! -L kisa ]; then
        echo "mysymlink: kisa sembolik link degil"
        return 1
    fi

    run "myreadlink kisa > hedef.txt" > /dev/null
    if [ "$(cat hedef.txt)" != "a.txt" ]; then
        echo "myreadlink: 'a.txt' bekleniyordu, gelen: '$(cat hedef.txt)'"
        return 1
    fi
    return 0
)
check "8 - mylink, mysymlink, myreadlink" t8a

# --- 8b. mychmod: mod sekizlik okunmali, gecersiz mod reddedilmeli ---
t8b() (
    mkdir t8b && cd t8b || return 1
    echo veri > a.txt
    chmod 644 a.txt

    run "mychmod 600 a.txt" > /dev/null
    if [ "$(stat -c %a a.txt)" != 600 ]; then
        echo "mychmod 600: izin $(stat -c %a a.txt) oldu"
        return 1
    fi

    # 9 sekizlik tabanda gecersiz: izin degismemeli, hata verilmeli.
    run "mychmod 9 a.txt 2> hata.txt" > /dev/null
    if [ "$(stat -c %a a.txt)" != 600 ] || ! grep -q "gecersiz mod" hata.txt; then
        echo "mychmod 9: gecersiz mod reddedilmedi"
        return 1
    fi
    return 0
)
check "8 - mychmod" t8b

# --- 8c. myumask: maskenin olusan dosyanin iznine etkisi ---
t8c() (
    mkdir t8c && cd t8c || return 1

    run "myumask 077 > u1.txt" > /dev/null
    if ! grep -q "olusan dosyanin izni: 0600" u1.txt; then
        echo "myumask 077: 0600 bekleniyordu"
        cat u1.txt
        return 1
    fi

    run "myumask 027 > u2.txt" > /dev/null
    if ! grep -q "olusan dosyanin izni: 0640" u2.txt; then
        echo "myumask 027: 0640 bekleniyordu"
        cat u2.txt
        return 1
    fi

    # Deneme dosyasi silinmis olmali (klasorde sadece u1.txt ve u2.txt).
    if [ "$(find . -name '.myumask_demo_*' | wc -l)" -ne 0 ]; then
        echo "myumask: deneme dosyasi silinmemis"
        return 1
    fi
    return 0
)
check "8 - myumask" t8c

# --- 9. unlink + acik fd ---
t9() (
    mkdir t9 && cd t9 || return 1
    if ! gcc -std=c11 -Wall -Wextra -Wpedantic -D_POSIX_C_SOURCE=200809L \
             "$ROOT/tests/unlink_demo.c" -o unlink_demo 2> derleme.txt; then
        echo "unlink_demo derlenemedi:"
        cat derleme.txt
        return 1
    fi
    if [ -s derleme.txt ]; then
        echo "unlink_demo derlenirken uyari verdi:"
        cat derleme.txt
        return 1
    fi
    if ! ./unlink_demo > demo.txt 2>&1 || ! grep -q "^PASS" demo.txt; then
        echo "unlink_demo basarisiz:"
        cat demo.txt
        return 1
    fi
    # Demo dosyasi geride kalmamali.
    if [ -e unlink_demo.tmp ]; then
        echo "unlink_demo.tmp hala dizinde"
        return 1
    fi
    return 0
)
check "9 - unlink + acik fd" t9

# --- 10a. mycat_bench: dort yontemin ciktisi kaynakla ayni ---
t10a() (
    mkdir t10a && cd t10a || return 1
    head -c 262144 /dev/urandom > src.bin
    # 0xFF baytlari: C yonteminde int/char hatasini yakalar.
    printf '\377\000\377\n' > ff.bin
    for _ in $(seq 1 200); do printf '\377\000\377\n'; done >> ff.bin

    for f in src.bin ff.bin; do
        for c in "A" "C" "B -b 128" "B -b 8192" "B -b 65536" \
                 "D -b 128" "D -b 8192" "D -b 65536"; do
            rm -f k.out
            # shellcheck disable=SC2086
            run "mycat_bench -m $c $f k.out" > /dev/null
            if ! cmp -s "$f" k.out; then
                echo "mycat_bench -m $c $f: kopya kaynakla ayni degil"
                return 1
            fi
        done
    done
    return 0
)
check "10 - mycat_bench dort yontem dogru kopyaliyor" t10a

# --- 10b. Olcum sonuclari kaydediliyor ---
t10b() (
    mkdir t10b && cd t10b || return 1
    if ! bash "$ROOT/tests/run_bench.sh" -s 1 -r 1 -o bo > bench.txt 2>&1; then
        echo "run_bench.sh basarisiz:"
        tail -5 bench.txt
        return 1
    fi
    # results.csv: baslik + 10 olcum, hepsi dogru.
    if [ "$(wc -l < bo/results.csv)" -ne 11 ] ||
       [ "$(grep -c ',evet$' bo/results.csv)" -ne 10 ]; then
        echo "results.csv beklenen 10 dogru olcumu icermiyor"
        cat bo/results.csv
        return 1
    fi
    if [ ! -s bo/summary.csv ] || [ ! -s bo/ortam.txt ]; then
        echo "summary.csv veya ortam.txt olusmadi"
        return 1
    fi
    # Sartname 4.6: her durum ayri hedef dosyaya yazmali.
    if [ "$(find bo -name 'dst_*.bin' | wc -l)" -ne 10 ]; then
        echo "her durum icin ayri hedef dosya (10 adet dst_*.bin) bekleniyordu"
        ls bo
        return 1
    fi
    return 0
)
check "10 - olcum sonuclari kaydediliyor" t10b
