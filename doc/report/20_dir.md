<!-- Sahibi: Burak. Hedef: ~600 kelime + Table 2, Table 3, Figure 2. -->

## [4.2] Design decisions: directory listing and inode tracking

<!-- myls -F: lstat (neden stat degil), sonekler / @ *, siralama (qsort), strdup/free.
mydu: iteratif kuyruk, ayni anda tek acik DIR*, . ve .. atlama, symlink takip edilmiyor,
(st_dev, st_ino) takibi dosyalar ve dizinler icin, nlink>1 optimizasyonu, -n secenegi,
hatada devam etme. -->

## [5.2] Experimental method: E2 (RQ2) and E3 (RQ3, H3)

<!-- E2: bagimsiz degiskenler dosya sayisi (100/1000/10000) ve derinlik (1/5/10);
olculen: gezinme suresi, dosya ve dizin sayisi, hata sayisi; sabit kosullar; olcum
yontemi (Python perf_counter + RUSAGE_CHILDREN, minishell acilisi dahil); 3 tekrar + isinma.
E3: bagimsiz degisken inode takibi acik/kapali; hard link'li ve hard link'siz agac;
olculen: hesaplanan toplam ve beklenen dogru deger. -->

## [6.2] Results: E2 and E3

**Table 2.** E2 traversal results (mean of 3 runs).

| Files | Depth | Directories | Mean real (s) | Errors | Correct |
|---|---|---|---|---|---|
| TODO | | | | | |

**Figure 2.** TODO (ornek: real time (s) vs. file count, derinlik basina bir seri)

**Table 3.** E3 total size with and without hard-link tracking.

| Tree | mydu (bytes) | mydu -n (bytes) | Expected (bytes) |
|---|---|---|---|
| with hard links | | | |
| without hard links | | | |

## [7.2] Discussion: RQ2 and H3

<!-- RQ2: dosya sayisinin etkisi; derinligin 1-10 araliginda olculebilir etkisi yok (neden);
kucuk agaclarda minishell acilisinin baskinligi; user/sys cozunurlugu; izin hatasi durumu.
H3: supported / partially supported / rejected? Neden. Sinirlamalar. -->
