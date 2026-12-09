/*
 * Dosya islemleri modulu: hard/sembolik link, izin, umask ve unlink
 * komutlari ile I/O tamponlama benchmark'i (mycat_bench).
 * Tum fonksiyonlar builtin imzasini kullanir: basarida 0, hatada 1 doner.
 * Sorumlu: Ogrenci 3 (Utku)
 */
#ifndef FILE_OPS_H
#define FILE_OPS_H

/* mylink kaynak hedef: kaynaga hard link olusturur (link). */
int builtin_mylink(int argc, char **argv);

/* mysymlink hedef link_adi: sembolik link olusturur (symlink). */
int builtin_mysymlink(int argc, char **argv);

/* myreadlink link_adi: sembolik linkin hedef yolunu yazdirir (readlink). */
int builtin_myreadlink(int argc, char **argv);

/* mychmod mod dosya: izin bitlerini sekizlik moda gore ayarlar (chmod). */
int builtin_mychmod(int argc, char **argv);

/*
 * myumask [maske]: maskesiz cagrida gecerli maskeyi yazdirir; maskeyle
 * cagrida maskeyi degistirip 0666 ile acilan bir dosyanin iznini gosterir.
 */
int builtin_myumask(int argc, char **argv);

/* myunlink dosya: dosya adini dizinden kaldirir (unlink). */
int builtin_myunlink(int argc, char **argv);

/*
 * mycat_bench -m A|B|C|D [-b tampon] kaynak hedef:
 * kaynagi dort yontemden biriyle hedefe kopyalar (E4 benchmark'i).
 */
int builtin_mycat_bench(int argc, char **argv);

#endif
