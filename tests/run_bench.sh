#!/usr/bin/env bash
#
# Sorumlu: Ogrenci 3 (Utku)
# mycat_bench olcum scripti (Deney E4: RQ4, H1, H2).
#
# 10 durumu (A, C ve B/D icin 128 B, 1 KiB, 8 KiB, 64 KiB) her biri
# REPEATS kez bash'in time komutuyla minishell uzerinden calistirir, her
# kopyayi cmp ile kaynakla karsilastirir ve sonuclari CSV'ye yazar.
# Sartname 4.6 geregi her durum ayri bir hedef dosyaya yazar
# (dst_<yontem>_<tampon>.bin); onceki calismadan kalan hedef her olcumden
# once silinip yeniden olusturulur.
#
# Kullanim (proje kok dizininden):
#   bash tests/run_bench.sh                # 20 MiB, 3 tekrar (rapor icin)
#   bash tests/run_bench.sh -s 1 -r 1      # 1 MiB, 1 tekrar (hizli deneme)
#
# Secenekler:
#   -s MiB   kaynak dosya boyutu (varsayilan 20)
#   -r N     her durum icin tekrar sayisi (varsayilan 3)
#   -o DIZIN cikti dizini (varsayilan bench_out)
#
# Ciktilar (cikti dizininde):
#   results.csv  her calistirma: yontem,tampon,tekrar,real_s,user_s,sys_s,dogru
#   summary.csv  her durumun ortalamasi
#   ortam.txt    olcum ortami (isletim sistemi, dosya sistemi, CPU, ...)
#   dst_*.bin    her durumun kopyasi (son tekrar), dogrulama icin saklanir
#
# Olcum yontemi: bash'in time komutu (TIMEFORMAT='%3R %3U %3S').
# Olculen sey "printf ... | minishell" komutunun tamami, yani minishell'in
# baslamasi + fork + mycat_bench'in kopyalamasi + cikis. time, beklenen alt
# sureclerin (child) user/sys surelerini de toplar.
# Neden /usr/bin/time degil: /usr/bin/time -f %e sureyi 10 ms
# cozunurlukle verir; B ve D yontemleri 20 MiB'i onlarca milisaniyede
# kopyaladigi icin farklar bu cozunurlukte kaybolur. bash'in time komutu
# milisaniye cozunurlugu verir.
# Shell'in baslama maliyeti birkac milisaniyedir; raporda belirtilmeli.

set -u
export LC_ALL=C            # ondalik ayirici her zaman nokta olsun

SIZE_MIB=20
REPEATS=3
OUT_DIR=bench_out

while getopts "s:r:o:h" opt; do
    case "$opt" in
        s) SIZE_MIB="$OPTARG" ;;
        r) REPEATS="$OPTARG" ;;
        o) OUT_DIR="$OPTARG" ;;
        *) sed -n '2,26p' "$0"; exit 1 ;;
    esac
done

case "$SIZE_MIB$REPEATS" in
    *[!0-9]*|'') echo "hata: -s ve -r pozitif tam sayi olmali" >&2; exit 1 ;;
esac
if [ "$SIZE_MIB" -lt 1 ] || [ "$REPEATS" -lt 1 ]; then
    echo "hata: -s ve -r en az 1 olmali" >&2
    exit 1
fi

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SHELL_BIN="$ROOT/minishell"

if [ ! -x "$SHELL_BIN" ]; then
    echo "hata: $SHELL_BIN bulunamadi, once 'make' calistirin" >&2
    exit 1
fi

mkdir -p "$OUT_DIR" || exit 1
OUT_DIR="$(cd "$OUT_DIR" && pwd)"
SRC="$OUT_DIR/src_${SIZE_MIB}MiB.bin"
RESULTS="$OUT_DIR/results.csv"
SUMMARY="$OUT_DIR/summary.csv"
ENVFILE="$OUT_DIR/ortam.txt"
TIMEFILE="$OUT_DIR/.time.tmp"

# Kaynak dosya: ayni boyutta varsa yeniden kullanilir (tum olcumler ayni veriyle).
if [ ! -f "$SRC" ] || [ "$(stat -c %s "$SRC")" -ne $((SIZE_MIB * 1024 * 1024)) ]; then
    echo "Kaynak dosya olusturuluyor: $SRC ($SIZE_MIB MiB)"
    head -c "${SIZE_MIB}M" /dev/urandom > "$SRC" || exit 1
fi

# Olcum ortami (rapor icin).
{
    echo "tarih: $(date '+%Y-%m-%d %H:%M:%S')"
    echo "isletim sistemi: $(. /etc/os-release 2>/dev/null && echo "$PRETTY_NAME")"
    echo "cekirdek: $(uname -r)"
    if grep -qi microsoft /proc/version 2>/dev/null; then
        echo "ortam: WSL"
    fi
    echo "cpu: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2- | sed 's/^ *//')"
    echo "cekirdek sayisi: $(nproc)"
    echo "bellek: $(free -h 2>/dev/null | awk '/^Mem:/ {print $2}')"
    echo "dosya sistemi: $(df -T "$OUT_DIR" | awk 'NR==2 {print $2}')"
    echo "kaynak dosya: $SIZE_MIB MiB ($(stat -c %s "$SRC") bayt)"
    echo "tekrar: $REPEATS"
    echo "olcum: bash time (TIMEFORMAT='%3R %3U %3S', milisaniye cozunurluk)"
    echo "olculen komut: printf 'mycat_bench ...\\nexit\\n' | minishell"
    echo "hedef dosya: her durum icin ayri (dst_<yontem>_<tampon>.bin)"
} > "$ENVFILE"

# Kaynagi bir kez okuyup page cache'e al: ilk olcum disk okumasiyla
# diger olcumlerden farkli kosulda yapilmasin.
cat "$SRC" > /dev/null

echo "yontem,tampon,tekrar,real_s,user_s,sys_s,dogru" > "$RESULTS"

CASES="A:1 B:128 B:1024 B:8192 B:65536 C:1 D:128 D:1024 D:8192 D:65536"
total=$(( $(echo $CASES | wc -w) * REPEATS ))
n=0
fail=0

for c in $CASES; do
    m="${c%%:*}"
    b="${c##*:}"
    DST="$OUT_DIR/dst_${m}_${b}.bin"
    for r in $(seq 1 "$REPEATS"); do
        n=$((n + 1))
        rm -f "$DST"
        if [ "$m" = "B" ] || [ "$m" = "D" ]; then
            cmd="mycat_bench -m $m -b $b \"$SRC\" \"$DST\""
            label="$m ($b B)"
        else
            cmd="mycat_bench -m $m \"$SRC\" \"$DST\""
            label="$m"
        fi
        printf '[%2d/%d] %-12s tekrar %d ... ' "$n" "$total" "$label" "$r"

        TIMEFORMAT='%3R %3U %3S'
        { time printf '%s\nexit\n' "$cmd" | "$SHELL_BIN" > /dev/null 2>&1 ; } 2> "$TIMEFILE"
        read -r real user sys < "$TIMEFILE"

        if cmp -s "$SRC" "$DST"; then
            ok=evet
        else
            ok=hayir
            fail=$((fail + 1))
        fi
        echo "$m,$b,$r,$real,$user,$sys,$ok" >> "$RESULTS"
        echo "real ${real}s  user ${user}s  sys ${sys}s  dogru: $ok"
    done
done
rm -f "$TIMEFILE"

# Ortalamalar.
awk -F, 'NR > 1 {
            key = $1 "," $2
            if (!(key in cnt)) order[++k] = key
            cnt[key]++; re[key] += $4; us[key] += $5; sy[key] += $6
            if ($7 != "evet") bad[key]++
         }
         END {
            print "yontem,tampon,olcum_sayisi,ort_real_s,ort_user_s,ort_sys_s,hatali_kopya"
            for (i = 1; i <= k; i++) {
                key = order[i]
                printf "%s,%d,%.3f,%.3f,%.3f,%d\n", key, cnt[key],
                       re[key] / cnt[key], us[key] / cnt[key],
                       sy[key] / cnt[key], bad[key] + 0
            }
         }' "$RESULTS" > "$SUMMARY"

echo
echo "Ortalamalar ($SIZE_MIB MiB, $REPEATS tekrar):"
column -s, -t "$SUMMARY" 2>/dev/null || cat "$SUMMARY"
echo
echo "Sonuclar: $RESULTS"
echo "Ozet:     $SUMMARY"
echo "Ortam:    $ENVFILE"

if [ "$fail" -ne 0 ]; then
    echo "UYARI: $fail kopya kaynakla ayni degil!" >&2
    exit 1
fi
exit 0
