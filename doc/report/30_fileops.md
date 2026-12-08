<!-- Sahibi: Utku. Hedef: ~600 kelime + Table 4, Figure 3, Figure 4. -->

## [4.3] Design decisions: file and link operations, benchmark

<!-- link/symlink/readlink (readlink '\0' eklemez), mychmod sekizlik ayristirma,
myumask gosterimi (0666 & ~mask, child'da calistigi icin kalici degil), myunlink ve acik fd.
mycat_bench: A/B/C/D, kisa yazma dongusu (write_all), C'de int degisken (0xFF/EOF),
D'de fclose oncesi fflush+ferror, ayni dosya kontrolu (O_TRUNC oncesi). -->

## [5.3] Experimental method: E4 (RQ4, H1, H2)

<!-- Bagimsiz degiskenler: yontem ve tampon boyutu. Olculen: real/user/sys, kopya dogrulugu (cmp).
Sabit kosullar: 20 MiB rastgele kaynak, ayni makine, page cache isitilmis, her durum ayri hedef.
Olcum komutu ve kapsami: bash time, minishell acilisi + fork + kopya + cikis; stdio
yontemlerinde fclose ile tamponun bosaltilmasi olcume dahil. Ortam: doc/e4/ortam.txt. -->

## [6.3] Results: E4

**Table 4.** E4 copy performance (doc/e4/table.md).

**Figure 3.** Mean real time per copy method, log scale (doc/e4/fig_all_methods.svg).

**Figure 4.** Mean real time vs. buffer size for methods B and D (doc/e4/fig_buffer_size.svg).

## [7.3] Discussion: H1 and H2

<!-- H1, H2 kararlari; syscall basina yaklasik 0.9 us; C'nin user agirligi; D'de stdio ic tamponu;
ilk tekrarin yavas olmasi (yeni hedef dosya); WSL2 ve ms cozunurlugu sinirlamalari. -->
