/*
 * Dizin modulu: myls -F listeleme ve mydu ile
 * ozyinelemesiz boyut ve inode analizi.
 * Sorumlu: Burak
 */

#ifndef DIR_MANAGER_H
#define DIR_MANAGER_H

/*
 * myls [-F] [dizin]
 * Isimleri siralar; -F ile /, @ ve * soneklerini ekler.
 * Basarida 0, hata varsa 1 doner.
 */
int builtin_myls(int argc, char **argv);

/*
 * mydu [-n] [dizin]
 * Normal dosyalarin mantiksal boyutunu bayt, KiB ve MiB olarak yazdirir.
 * -n dosyalarin hard link takibini kapatir; dizin takibi korunur.
 * Basarida 0, hata veya eksik toplam durumunda 1 doner.
 */
int builtin_mydu(int argc, char **argv);

#endif
