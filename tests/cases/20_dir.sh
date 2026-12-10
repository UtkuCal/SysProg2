#!/usr/bin/env bash
# Burak: dizin komutlari testleri.
# tests/test_suite.sh tarafindan yuklenir.

# Test agaci:
#   dosya.txt       10 bayt, toplam 3 hard link
#   calistir         3 bayt, calistirilabilir
#   alt/ic/ek.txt    5 bayt
# Symlink'ler toplama katilmamali.
dir_test_tree() {
    mkdir -p agac/alt/ic || return 1

    printf '1234567890' > agac/dosya.txt || return 1
    printf 'abc' > agac/calistir || return 1
    printf '12345' > agac/alt/ic/ek.txt || return 1

    chmod 700 agac/calistir || return 1

    ln agac/dosya.txt agac/hard1.txt || return 1
    ln agac/dosya.txt agac/alt/hard2.txt || return 1

    ln -s dosya.txt agac/baglanti || return 1
    ln -s olmayan.txt agac/kirik-link || return 1

    # Ust dizine donen symlink: takip edilmemeli.
    ln -s ../.. agac/alt/ic/geri || return 1
}

# --- 6. myls -F: sonekler ve siralama ---
t6() (
    mkdir t6 && cd t6 || return 1
    dir_test_tree || return 1

    run "myls -F agac > liste.txt" > /dev/null

    printf '%s\n' \
        './' \
        '../' \
        'alt/' \
        'baglanti@' \
        'calistir*' \
        'dosya.txt' \
        'hard1.txt' \
        'kirik-link@' > beklenen.txt || return 1

    if ! cmp -s beklenen.txt liste.txt; then
        echo "myls -F: sonekler veya siralama hatali"
        diff -u beklenen.txt liste.txt
        return 1
    fi

    return 0
)

check "6 - myls -F sonekler ve siralama" t6

# --- 7. mydu: hard link'li ve hard link'siz agaclar ---
t7() (
    mkdir t7 && cd t7 || return 1
    dir_test_tree || return 1

    # Hard link'ler bir kez: 10 + 3 + 5 = 18 bayt.
    run "mydu agac > du.txt" > /dev/null

    printf '%s\n' \
        '18 bayt (0.02 KiB, 0.00 MiB)' \
        > beklenen-du.txt || return 1

    if ! cmp -s beklenen-du.txt du.txt; then
        echo "mydu: hard link bir kez sayilmali; toplam 18 bayt olmali"
        diff -u beklenen-du.txt du.txt
        return 1
    fi

    # -n: 10 baytlik dosyanin uc ismi de sayilir.
    # 10 + 10 + 10 + 3 + 5 = 38 bayt.
    run "mydu -n agac > du-n.txt" > /dev/null

    printf '%s\n' \
        '38 bayt (0.04 KiB, 0.00 MiB)' \
        > beklenen-du-n.txt || return 1

    if ! cmp -s beklenen-du-n.txt du-n.txt; then
        echo "mydu -n: her hard link sayilmali; toplam 38 bayt olmali"
        diff -u beklenen-du-n.txt du-n.txt
        return 1
    fi

    # Ayni boyutlar, fakat her isim bagimsiz bir dosya.
    mkdir -p linksiz/alt/ic || return 1

    printf '1234567890' > linksiz/dosya.txt || return 1
    printf '1234567890' > linksiz/kopya1.txt || return 1
    printf '1234567890' > linksiz/alt/kopya2.txt || return 1
    printf 'abc' > linksiz/calistir || return 1
    printf '12345' > linksiz/alt/ic/ek.txt || return 1

    # Hard link yok: her iki mod da 38 bayt vermeli.
    run "mydu linksiz > linksiz-du.txt" > /dev/null
    run "mydu -n linksiz > linksiz-du-n.txt" > /dev/null

    printf '%s\n' \
        '38 bayt (0.04 KiB, 0.00 MiB)' \
        > beklenen-linksiz.txt || return 1

    if ! cmp -s beklenen-linksiz.txt linksiz-du.txt; then
        echo "mydu: hard link'siz agacta toplam 38 bayt olmali"
        diff -u beklenen-linksiz.txt linksiz-du.txt
        return 1
    fi

    if ! cmp -s beklenen-linksiz.txt linksiz-du-n.txt; then
        echo "mydu -n: hard link'siz agacta toplam 38 bayt olmali"
        diff -u beklenen-linksiz.txt linksiz-du-n.txt
        return 1
    fi

    return 0
)

check "7 - mydu ve mydu -n hard link sayimi" t7
