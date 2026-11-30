/*
 * Sorumlu: Ogrenci 3 (Utku)
 * Dosya ve link islemleri + I/O tamponlama benchmark'i.
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <limits.h>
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

/* Henuz yazilmamis komutlar (sonraki gunler). */
#define NOT_YET(name)                                         \
    int builtin_##name(int argc, char **argv)                 \
    {                                                         \
        (void)argc; (void)argv;                               \
        fprintf(stderr, #name ": henuz yazilmadi\n");         \
        return 1;                                             \
    }

NOT_YET(mychmod)
NOT_YET(myumask)
NOT_YET(myunlink)
NOT_YET(mycat_bench)
