/*
 * Sorumlu: Ogrenci 3 (Utku)
 * Dosya ve link islemleri + I/O tamponlama benchmark'i.
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "file_ops.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/* mylink kaynak hedef: kaynak dosyaya ikinci bir isim (hard link) verir. */
int builtin_mylink(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "kullanim: mylink kaynak hedef\n");
        return 1;
    }
    if (link(argv[1], argv[2]) == -1) {
        fprintf(stderr, "mylink: %s -> %s: %s\n",
                argv[1], argv[2], strerror(errno));
        return 1;
    }
    return 0;
}

/* mysymlink hedef link_adi: hedef yolunu iceren bir sembolik link olusturur. */
int builtin_mysymlink(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "kullanim: mysymlink hedef link_adi\n");
        return 1;
    }
    if (symlink(argv[1], argv[2]) == -1) {
        fprintf(stderr, "mysymlink: %s -> %s: %s\n",
                argv[1], argv[2], strerror(errno));
        return 1;
    }
    return 0;
}

/* myreadlink link_adi: sembolik linkin icindeki hedef yolunu yazdirir. */
int builtin_myreadlink(int argc, char **argv)
{
    char buf[PATH_MAX];
    ssize_t n;

    if (argc != 2) {
        fprintf(stderr, "kullanim: myreadlink link_adi\n");
        return 1;
    }
    /* readlink sonuna '\0' koymaz; bunun icin bir bayt yer birakiyoruz. */
    n = readlink(argv[1], buf, sizeof buf - 1);
    if (n == -1) {
        fprintf(stderr, "myreadlink: %s: %s\n", argv[1], strerror(errno));
        return 1;
    }
    buf[n] = '\0';
    printf("%s\n", buf);
    return 0;
}

/* Sekizlik tabanda yazilmis bir izin/maske degerini okur (ornek: "755").
 * Gecerliyse 0 doner ve sonucu *out'a yazar; gecersizse -1 doner. */
static int parse_octal(const char *s, long max, mode_t *out)
{
    char *end;
    long val;

    errno = 0;
    val = strtol(s, &end, 8);
    if (errno != 0 || end == s || *end != '\0' || val < 0 || val > max)
        return -1;
    *out = (mode_t)val;
    return 0;
}

/* mychmod mod dosya: dosyanin izin bitlerini degistirir (mod sekizlik). */
int builtin_mychmod(int argc, char **argv)
{
    mode_t mode;

    if (argc != 3) {
        fprintf(stderr, "kullanim: mychmod mod dosya (ornek: mychmod 644 a.txt)\n");
        return 1;
    }
    if (parse_octal(argv[1], 07777, &mode) == -1) {
        fprintf(stderr, "mychmod: gecersiz mod: %s (sekizlik olmali, ornek 755)\n",
                argv[1]);
        return 1;
    }
    if (chmod(argv[2], mode) == -1) {
        fprintf(stderr, "mychmod: %s: %s\n", argv[2], strerror(errno));
        return 1;
    }
    return 0;
}

/* myumask [maske]: maskenin etkisini gosterir.
 * Builtin'ler child surecte calistigi icin umask degisikligi shell'e
 * kalici olarak gecmez; bu yuzden etki ayni fonksiyon icinde, 0666
 * izniyle istenen bir dosya olusturulup gercek izinleri yazdirilarak
 * gosterilir. Arguman verilmezse sadece mevcut maske yazdirilir. */
int builtin_myumask(int argc, char **argv)
{
    mode_t new_mask, old_mask;
    char demo[64];
    struct stat st;
    int fd;
    int result = 0;

    if (argc == 1) {
        old_mask = umask(0);
        umask(old_mask);              /* okumak icin degistirip geri aliyoruz */
        printf("%04o\n", (unsigned)old_mask);
        return 0;
    }
    if (argc != 2) {
        fprintf(stderr, "kullanim: myumask [maske] (ornek: myumask 077)\n");
        return 1;
    }
    if (parse_octal(argv[1], 0777, &new_mask) == -1) {
        fprintf(stderr, "myumask: gecersiz maske: %s (sekizlik olmali, ornek 022)\n",
                argv[1]);
        return 1;
    }

    old_mask = umask(new_mask);
    printf("eski maske: %04o\nyeni maske: %04o\n",
           (unsigned)old_mask, (unsigned)new_mask);

    /* Etkiyi goster: 0666 istenir, gercek izin 0666 & ~maske olur. */
    snprintf(demo, sizeof demo, ".myumask_demo_%ld", (long)getpid());
    fd = open(demo, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd == -1) {
        fprintf(stderr, "myumask: deneme dosyasi olusturulamadi: %s\n",
                strerror(errno));
        return 1;
    }
    if (fstat(fd, &st) == -1) {
        fprintf(stderr, "myumask: fstat: %s\n", strerror(errno));
        close(fd);
        unlink(demo);
        return 1;
    }
    printf("istenen izin: 0666 -> olusan dosyanin izni: %04o\n",
           (unsigned)(st.st_mode & 0777));

    /* Temizlik: ikisini de dene, biri bile basarisizsa 1 don. */
    if (close(fd) == -1) {
        fprintf(stderr, "myumask: close: %s\n", strerror(errno));
        result = 1;
    }
    if (unlink(demo) == -1) {
        fprintf(stderr, "myumask: %s silinemedi: %s\n", demo, strerror(errno));
        result = 1;
    }
    return result;
}

/* myunlink dosya: dosya adini dizinden kaldirir. Baska hard link ya da
 * acik fd yoksa dosyanin verisi de serbest birakilir. */
int builtin_myunlink(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "kullanim: myunlink dosya\n");
        return 1;
    }
    if (unlink(argv[1]) == -1) {
        fprintf(stderr, "myunlink: %s: %s\n", argv[1], strerror(errno));
        return 1;
    }
    return 0;
}

/* Henuz yazilmamis komutlar (sonraki gunler). */
#define NOT_YET(name)                                         \
    int builtin_##name(int argc, char **argv)                 \
    {                                                         \
        (void)argc; (void)argv;                               \
        fprintf(stderr, #name ": henuz yazilmadi\n");         \
        return 1;                                             \
    }

NOT_YET(mycat_bench)
