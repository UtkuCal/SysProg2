#!/usr/bin/env bash
# Ahmet: yonlendirme testleri (sartname 7.1, senaryo 3-5).
# tests/test_suite.sh tarafindan yuklenir.

# --- 3. < girdi yonlendirmesi ---
t3() (
    mkdir t3 && cd t3 || return 1
    printf 'satir1\nsatir2\n' > input.txt || return 1

    run "cat < input.txt" > ekran.txt
    if ! grep -q "satir1" ekran.txt || ! grep -q "satir2" ekran.txt; then
        echo "cat < input.txt: beklenen satirlar okunmadi"
        cat ekran.txt
        return 1
    fi

    run "cat < input.txt > cikti.txt" > /dev/null
    if ! cmp -s input.txt cikti.txt; then
        echo "cat < input.txt > cikti.txt: icerik birebir eslesmedi"
        diff -u input.txt cikti.txt
        return 1
    fi
    return 0
)
check "3 - < girdi yonlendirmesi" t3

# --- 4a. > out.txt 2>&1 (stdout ve stderr birlikte dosyada) ---
t4a() (
    mkdir t4a && cd t4a || return 1
    touch var_dosya || return 1

    run "ls var_dosya yok_dosya > out.txt 2>&1" > ekran.txt
    if ! grep -qx "var_dosya" out.txt || ! grep -q "yok_dosya" out.txt; then
        echo "> out.txt 2>&1: stdout ve stderr out.txt icinde olmali"
        cat out.txt
        return 1
    fi
    if grep -q "var_dosya" ekran.txt || grep -q "yok_dosya" ekran.txt; then
        echo "> out.txt 2>&1: ekrana cikti sizmamali"
        cat ekran.txt
        return 1
    fi
    return 0
)
check "4 - > out.txt 2>&1 (ikisi de dosyada)" t4a

# --- 4b. 2>&1 > out.txt (stdout dosyada, stderr ekranda) ---
t4b() (
    mkdir t4b && cd t4b || return 1
    touch var_dosya || return 1

    run "ls var_dosya yok_dosya 2>&1 > out.txt" > ekran.txt
    if ! grep -qx "var_dosya" out.txt || grep -q "yok_dosya" out.txt; then
        echo "2>&1 > out.txt: out.txt icinde sadece var_dosya olmali"
        cat out.txt
        return 1
    fi
    if ! grep -q "yok_dosya" ekran.txt || grep -q "var_dosya" ekran.txt; then
        echo "2>&1 > out.txt: hata ekrana gitmeli, var_dosya ekranda olmamali"
        cat ekran.txt
        return 1
    fi
    return 0
)
check "4 - 2>&1 > out.txt (hata ekranda, cikti dosyada)" t4b

# --- 4c. 2> err.txt (sadece stderr dosyada, stdout ekranda) ---
t4c() (
    mkdir t4c && cd t4c || return 1
    touch var_dosya || return 1

    run "ls var_dosya yok_dosya 2> err.txt" > ekran.txt
    if ! grep -q "yok_dosya" err.txt || grep -q "var_dosya" err.txt; then
        echo "2> err.txt: err.txt icinde sadece hata olmali"
        cat err.txt
        return 1
    fi
    if ! grep -q "var_dosya" ekran.txt || grep -q "yok_dosya" ekran.txt; then
        echo "2> err.txt: ekranda sadece var_dosya olmali"
        cat ekran.txt
        return 1
    fi
    return 0
)
check "4 - 2> (sadece stderr dosyada)" t4c

# --- 5. N> (3> ve 9>) ---
t5() (
    mkdir t5 && cd t5 || return 1

    run "sh -c 'echo merhaba >&3' 3> out3.txt" > /dev/null
    if [ "$(cat out3.txt 2>/dev/null)" != "merhaba" ]; then
        echo "3> out3.txt: 'merhaba' bekleniyordu, gelen: '$(cat out3.txt 2>/dev/null)'"
        return 1
    fi

    run "sh -c 'echo dokuz >&9' 9> out9.txt" > /dev/null
    if [ "$(cat out9.txt 2>/dev/null)" != "dokuz" ]; then
        echo "9> out9.txt: 'dokuz' bekleniyordu, gelen: '$(cat out9.txt 2>/dev/null)'"
        return 1
    fi
    return 0
)
check "5 - N> (3> ve 9>)" t5
