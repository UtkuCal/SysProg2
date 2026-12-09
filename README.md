# SysProg2 — Mini-Shell ve Dosya Sistemi Analiz Aracı

SWE-301 Sistem Programlama, Proje 2 (2026–2027 Güz) — Sakarya Üniversitesi

C (POSIX) ile yazılmış, yönlendirme destekli bir mini-shell ve bu shell içinden
çalışan dosya sistemi analiz araçları. Dış kütüphane kullanılmaz.

## Ekip ve modüller

| Üye | Modül | Dosyalar | Deney |
|---|---|---|---|
| Ahmet Öztürk | Mini-shell ve yönlendirme | `src/shell.c`, `src/redirection.c` | E1 (RQ1, H4) |
| Muhammet Burak Özyurt | Dizin ve inode analizi | `src/dir_manager.c` | E2 (RQ2), E3 (RQ3, H3) |
| Oğulcan Utku Çal | Dosya işlemleri ve benchmark | `src/file_ops.c` | E4 (RQ4, H1, H2) |

Ortak dosyalar: `src/main.c`, `src/builtins.c`, `include/builtins.h`, `Makefile`.

## Derleme ve çalıştırma

Gereksinimler: Linux (Ubuntu / WSL2 üzerinde denendi), `gcc`, `make`.
Testler ve deney scriptleri için ayrıca `bash` ve `python3`.

```bash
make          # minishell'i derler (-Wall -Wextra -Wpedantic, uyarısız)
./minishell   # etkileşimli kabuğu başlatır; exit ya da Ctrl-D ile çıkılır
make test     # otomatik testleri çalıştırır
make clean    # derleme çıktılarını ve geçici ölçüm dosyalarını siler
```

## Desteklenen komutlar

Dış komutlar `PATH` üzerinden `execvp` ile çalıştırılır (`ls`, `cat`, `echo` ...).
Aşağıdaki yerleşik komutlar shell'in içinde tanımlıdır:

| Komut | Açıklama |
|---|---|
| `myls [-F] [dizin]` | Dizin içeriğini sıralı listeler; `-F` ile `/` dizin, `@` sembolik link, `*` çalıştırılabilir dosya. Varsayılan dizin `.` |
| `mydu [-n] [dizin]` | Normal dosyaların toplam mantıksal boyutunu bayt, KiB ve MiB olarak yazar; hard link'li dosyayı bir kez sayar. `-n` dosya inode takibini kapatır |
| `mylink kaynak hedef` | Hard link oluşturur |
| `mysymlink hedef link_adi` | Sembolik link oluşturur |
| `myreadlink link_adi` | Sembolik linkin hedef yolunu yazar |
| `mychmod mod dosya` | İzinleri sekizlik moda göre ayarlar (ör. `755`) |
| `myumask [maske]` | Maskesiz çağrıda geçerli maskeyi yazar; maskeyle çağrıda maskeyi değiştirip 0666 ile oluşturulan bir dosyanın iznini gösterir |
| `myunlink dosya` | Dosya adını dizinden kaldırır |
| `mycat_bench -m A\|B\|C\|D [-b tampon] kaynak hedef` | Dosyayı dört yöntemden biriyle kopyalar (E4): A `read`/`write` 1 bayt, B `read`/`write` tamponlu, C `fgetc`/`fputc`, D `fread`/`fwrite` tamponlu. Tampon 1–1048576 bayt, varsayılan 8192 |
| `exit` | Kabuktan çıkar |

Örnekler:

```text
minishell$ myls -F doc
minishell$ mydu -n tests
minishell$ mysymlink README.md kisayol
minishell$ myreadlink kisayol
minishell$ mychmod 600 notlar.txt
minishell$ myumask 027
minishell$ mycat_bench -m B -b 65536 kaynak.bin hedef.bin
```

Tek ve çift tırnak desteklenir: `echo "iki kelime" 'tek arguman'`.

## Yönlendirmeler

Desteklenen operatörler: `>`, `>>`, `<`, `N>` (`2>` dahil), `N>>`, `N>&M` (`2>&1` dahil).
Yönlendirmeler çocuk süreçte, komut çalıştırılmadan önce **soldan sağa** uygulanır.

```text
minishell$ ls > liste.txt                  # stdout dosyaya
minishell$ ls >> liste.txt                 # stdout dosyanın sonuna
minishell$ cat < liste.txt                 # stdin dosyadan
minishell$ ls yok 2> hata.txt              # sadece stderr dosyaya
minishell$ ls . yok > out.txt 2>&1         # stdout ve stderr ikisi de out.txt'ye
minishell$ ls . yok 2>&1 > out.txt         # stdout out.txt'ye, stderr terminale
minishell$ sh -c 'echo merhaba >&3' 3> fd3.txt
```

Son iki `ls` satırındaki fark sıradan gelir: `2>&1`, o anda fd 1'in gösterdiği
hedefi kopyalar. Önce `> out.txt` uygulanırsa iki akış da dosyaya gider; önce
`2>&1` uygulanırsa stderr hâlâ terminali gösteren eski fd 1'e bağlanır (E1, H4).

## Hata durumları

| Durum | Davranış |
|---|---|
| Olmayan komut | `minishell: <komut>: command not found`, çocuk süreç 127 ile çıkar |
| Çalıştırılamayan dosya (izin vb.) | `perror` mesajı, çocuk süreç 126 ile çıkar |
| Eksik dosya adı (`ls >`) | `minishell: sozdizimi hatasi: yonlendirme icin dosya adi eksik` |
| Kapanmamış tırnak | `minishell: kapanmamis tirnak` |
| Açılamayan yönlendirme dosyası | Dosya yolu ile birlikte hata mesajı, komut çalıştırılmaz |
| Yerleşik komut hataları | Komut adı ve ilgili yol ile mesaj (ör. `myls: dizin: Permission denied`); `mydu` erişemediği dizinleri atlayıp devam eder ve toplamın eksik olabileceğini bildirir |

Boş satır bir şey yapmaz. Hiçbir hata kabuğu sonlandırmaz.

## Testler

```bash
make test
```

`tests/test_suite.sh` kendi içindeki iki senaryoyu çalıştırır, ardından
`tests/cases/` altındaki dosyaları sırayla yükler; her kontrol için PASS/FAIL,
sonunda toplamı yazar (şu an 15 PASS). Şartnamedeki 10 minimum test senaryosunun
hepsi kapsanır:

| Dosya | Senaryolar |
|---|---|
| `tests/test_suite.sh` | 1 dış komut, 2 `>` ve `>>` |
| `tests/cases/10_shell.sh` | 3 `<`, 4 `2>` ve `2>&1` (iki sıra), 5 `N>` |
| `tests/cases/20_dir.sh` | 6 `myls -F`, 7 `mydu` ve `mydu -n` (hard link'li ve hard link'siz ağaç) |
| `tests/cases/30_fileops.sh` | 8 link, `mychmod`, `myumask`, 9 unlink + açık fd, 10 `mycat_bench` dört yöntem |

Test verisi her çalıştırmada script'ler tarafından geçici bir klasörde
(`mktemp -d`) üretilir ve sonunda silinir; bu yüzden `tests/testdata/` ve
`tests/expected/` boştur. Testler root yetkisi gerektirmez. `tests/unlink_demo.c`
test 9 tarafından derlenip çalıştırılan bağımsız unlink demosudur.

## Deneyler

Her deneyin script'i, ham çıktıları, tablosu ve ölçüm ortamı `doc/` altındadır.
Script'ler proje kök dizininden, `make` sonrasında çalıştırılır; mevcut sonuç
dosyalarının üzerine yazar.

| Deney | Konu | Çalıştırma | Çıktılar |
|---|---|---|---|
| E1 | Yönlendirme sırası (RQ1, H4) | `bash doc/e1/run_e1.sh` | `doc/e1/` |
| E2 | Dosya sayısı ve derinliğin gezinmeye etkisi (RQ2) | `bash doc/e2/run_e2.sh` | `doc/e2/` |
| E3 | Hard link takibinin toplam boyuta etkisi (RQ3, H3) | `bash doc/e3/run_e3.sh` | `doc/e3/` |
| E4 | I/O tamponlama yöntemleri (RQ4, H1, H2) | `bash tests/run_bench.sh` | `bench_out/` |

E4 tablosunu ve grafiklerini güncellemek için ölçüm sonrası:

```bash
cp bench_out/results.csv bench_out/summary.csv bench_out/ortam.txt doc/e4/
python3 doc/e4/e4_tablo.py      # doc/e4/table.md ve iki .svg grafiği üretir
```

`bench_out/` geçici ölçüm klasörüdür (yaklaşık 220 MiB), repoya eklenmez ve
`make clean` ile silinir.

## Klasör yapısı

```text
Makefile
README.md
include/            başlık dosyaları
src/                main.c, shell.c, redirection.c, builtins.c, dir_manager.c, file_ops.c
tests/
  test_suite.sh     make test giriş noktası
  cases/            modül başına test dosyaları
  run_bench.sh      E4 ölçüm script'i
  unlink_demo.c     unlink + açık fd demosu
doc/
  e1/ e2/ e3/ e4/   deney script'leri, sonuçları ve tabloları
  report/           rapor bölümleri (Markdown)
```

## Bilinen sınırlamalar

Mini-shell ve yönlendirme:
- Boru hattı (`|`), arka plan çalıştırma (`&`), `&&`, `||`, `;`, ortam değişkeni
  genişletme (`$VAR`), joker karakterler (`*`, `?`) ve ters eğik çizgi (`\`) ile
  kaçış desteklenmez. Satırda tek komut çalıştırılır.
- `exit` dışındaki yerleşik komutlar, yönlendirmelerin ana kabuğu etkilememesi
  için çocuk süreçte çalışır. Bu yüzden `cd` yoktur ve `myumask` ile yapılan
  değişiklik kabukta kalıcı olmaz.
- Sabit sınırlar: satır en fazla 4095 karakter (daha uzun satırlar bölünür ve
  kalan kısım ayrı bir komut olarak okunur), en fazla 128 argüman, 256 token ve
  komut başına 64 yönlendirme.

Dizin modülü:
- `myls`, `.` ve `..` girdilerini de listeler; sıralama bayt sırasına göredir (`strcmp`).
- Sembolik linkler takip edilmez; `mydu` linkin kendisini de hedefini de toplama katmaz.
- `mydu` yalnızca normal dosyaların mantıksal boyutunu (`st_size`) toplar; diskte
  ayrılan blok miktarını ölçmez.

Dosya işlemleri ve benchmark:
- `myreadlink` yalnızca sembolik linklerde çalışır; normal dosyada `Invalid argument` verir.
- `mycat_bench` süresi kabuk üzerinden ölçüldüğü için minishell'in açılış ve
  süreç oluşturma maliyetini de içerir; bu, çok kısa ölçümlerde (birkaç ms) belirgindir.
- E4 ölçümleri WSL2 üzerinde, milisaniye çözünürlükte alınmıştır.
