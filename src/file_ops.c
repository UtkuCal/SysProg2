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

/* ------------------------------------------------------------------ */
/* mycat_bench: I/O tamponlama benchmark'i                             */
/* ------------------------------------------------------------------ */

#define BENCH_DEFAULT_BUF 8192
#define BENCH_MAX_BUF     (1024 * 1024)

/* Kaynak ve hedef ayni dosyaysa (ayni st_dev + st_ino) 1 doner.
 * Hedef henuz yoksa 0 doner. O_TRUNC kaynagi silmesin diye
 * hedef acilmadan ONCE cagrilmalidir. */
static int same_file(const char *src, const char *dst)
{
    struct stat s1, s2;

    if (stat(src, &s1) == -1 || stat(dst, &s2) == -1)
        return 0;
    return s1.st_dev == s2.st_dev && s1.st_ino == s2.st_ino;
}

/* Yontem A: read/write ile bayt bayt kopyalama.
 * Kopyalanan bayt sayisini *copied'a yazar; hata olursa -1 doner. */
static int copy_byte_syscall(int in, int out, const char *src,
                             const char *dst, long long *copied)
{
    unsigned char c;
    ssize_t r, w;

    *copied = 0;
    for (;;) {
        r = read(in, &c, 1);
        if (r == 0)
            return 0;                       /* dosya sonu */
        if (r == -1) {
            fprintf(stderr, "mycat_bench: %s okunamadi: %s\n",
                    src, strerror(errno));
            return -1;
        }
        w = write(out, &c, 1);
        if (w != 1) {
            fprintf(stderr, "mycat_bench: %s yazilamadi: %s\n",
                    dst, w == -1 ? strerror(errno) : "eksik yazma");
            return -1;
        }
        (*copied)++;
    }
}

/* Tamponun n baytinin tamamini yazar. write() istenenden az yazabilir
 * (kisa yazma); kalan kisim dongude tekrar yazilir. Hata: -1 */
static int write_all(int fd, const unsigned char *buf, size_t n)
{
    while (n > 0) {
        ssize_t w = write(fd, buf, n);

        if (w == -1)
            return -1;
        if (w == 0) {                       /* ilerleme yok: sonsuz donguyu onle */
            errno = EIO;
            return -1;
        }
        buf += w;
        n -= (size_t)w;
    }
    return 0;
}

/* Yontem B: read/write ile tamponlu kopyalama. */
static int copy_buffered_syscall(int in, int out, size_t bufsize,
                                 const char *src, const char *dst,
                                 long long *copied)
{
    unsigned char *buf = malloc(bufsize);
    ssize_t r;
    int rc = 0;

    *copied = 0;
    if (buf == NULL) {
        fprintf(stderr, "mycat_bench: tampon ayrilamadi: %s\n", strerror(errno));
        return -1;
    }
    for (;;) {
        r = read(in, buf, bufsize);
        if (r == 0)
            break;                          /* dosya sonu */
        if (r == -1) {
            fprintf(stderr, "mycat_bench: %s okunamadi: %s\n",
                    src, strerror(errno));
            rc = -1;
            break;
        }
        if (write_all(out, buf, (size_t)r) == -1) {
            fprintf(stderr, "mycat_bench: %s yazilamadi: %s\n",
                    dst, strerror(errno));
            rc = -1;
            break;
        }
        *copied += r;
    }
    free(buf);
    return rc;
}

/* Yontem C: fgetc/fputc ile karakter karakter kopyalama.
 * c int olmali: char olsaydi 0xFF bayti EOF (-1) ile karisirdi. */
static int copy_char_stdio(FILE *in, FILE *out, const char *src,
                           const char *dst, long long *copied)
{
    int c;

    *copied = 0;
    while ((c = fgetc(in)) != EOF) {
        if (fputc(c, out) == EOF) {
            fprintf(stderr, "mycat_bench: %s yazilamadi: %s\n",
                    dst, strerror(errno));
            return -1;
        }
        (*copied)++;
    }
    if (ferror(in)) {                       /* EOF mu, okuma hatasi mi? */
        fprintf(stderr, "mycat_bench: %s okunamadi: %s\n",
                src, strerror(errno));
        return -1;
    }
    return 0;
}

/* Yontem D: fread/fwrite ile tamponlu kopyalama. */
static int copy_buffered_stdio(FILE *in, FILE *out, size_t bufsize,
                               const char *src, const char *dst,
                               long long *copied)
{
    unsigned char *buf = malloc(bufsize);
    size_t n;
    int rc = 0;

    *copied = 0;
    if (buf == NULL) {
        fprintf(stderr, "mycat_bench: tampon ayrilamadi: %s\n", strerror(errno));
        return -1;
    }
    for (;;) {
        n = fread(buf, 1, bufsize, in);
        if (n > 0) {
            if (fwrite(buf, 1, n, out) != n) {
                fprintf(stderr, "mycat_bench: %s yazilamadi: %s\n",
                        dst, strerror(errno));
                rc = -1;
                break;
            }
            *copied += (long long)n;
        }
        if (n < bufsize) {                  /* ya dosya sonu ya da hata */
            if (ferror(in)) {
                fprintf(stderr, "mycat_bench: %s okunamadi: %s\n",
                        src, strerror(errno));
                rc = -1;
            }
            break;
        }
    }
    free(buf);
    return rc;
}

/* A ve B: dosya tanimlayicilariyla (sistem cagrilari) kopyalar. */
static int run_syscall_method(char method, const char *src, const char *dst,
                              size_t bufsize, long long *copied)
{
    int in, out, rc;

    in = open(src, O_RDONLY);
    if (in == -1) {
        fprintf(stderr, "mycat_bench: %s: %s\n", src, strerror(errno));
        return 1;
    }
    /* Onceki calismalardan kalan hedef her seferinde sifirlanir. */
    out = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out == -1) {
        fprintf(stderr, "mycat_bench: %s: %s\n", dst, strerror(errno));
        close(in);
        return 1;
    }

    if (method == 'A')
        rc = copy_byte_syscall(in, out, src, dst, copied);
    else
        rc = copy_buffered_syscall(in, out, bufsize, src, dst, copied);
    rc = (rc == 0) ? 0 : 1;

    if (close(in) == -1) {
        fprintf(stderr, "mycat_bench: %s kapatilamadi: %s\n",
                src, strerror(errno));
        rc = 1;
    }
    if (close(out) == -1) {
        fprintf(stderr, "mycat_bench: %s kapatilamadi: %s\n",
                dst, strerror(errno));
        rc = 1;
    }
    return rc;
}

/* C ve D: stdio akislariyla kopyalar. Tamponda kalan veri fflush ile
 * diske yazilir ve olcum bu bosaltmayi da kapsar. */
static int run_stdio_method(char method, const char *src, const char *dst,
                            size_t bufsize, long long *copied)
{
    FILE *in, *out;
    int rc;

    in = fopen(src, "rb");
    if (in == NULL) {
        fprintf(stderr, "mycat_bench: %s: %s\n", src, strerror(errno));
        return 1;
    }
    out = fopen(dst, "wb");                 /* "wb" = O_CREAT | O_TRUNC */
    if (out == NULL) {
        fprintf(stderr, "mycat_bench: %s: %s\n", dst, strerror(errno));
        fclose(in);
        return 1;
    }

    if (method == 'C')
        rc = copy_char_stdio(in, out, src, dst, copied);
    else
        rc = copy_buffered_stdio(in, out, bufsize, src, dst, copied);
    rc = (rc == 0) ? 0 : 1;

    /* Yazma hatalari fclose'dan ONCE kontrol edilir. Kopyalama sirasinda
     * hata zaten bildirildiyse ayni mesaj ikinci kez basilmaz. */
    if (fflush(out) == EOF || ferror(out)) {
        if (rc == 0)
            fprintf(stderr, "mycat_bench: %s yazilamadi: %s\n",
                    dst, strerror(errno));
        rc = 1;
    }
    if (fclose(in) == EOF) {
        fprintf(stderr, "mycat_bench: %s kapatilamadi: %s\n",
                src, strerror(errno));
        rc = 1;
    }
    if (fclose(out) == EOF) {
        fprintf(stderr, "mycat_bench: %s kapatilamadi: %s\n",
                dst, strerror(errno));
        rc = 1;
    }
    return rc;
}

/* mycat_bench kullanim bilgisini stderr'e yazar. */
static void bench_usage(void)
{
    fprintf(stderr,
            "kullanim: mycat_bench -m A|B|C|D [-b tampon] kaynak hedef\n"
            "  A: read/write 1 bayt      B: read/write tamponlu\n"
            "  C: fgetc/fputc            D: fread/fwrite tamponlu\n"
            "  tampon: 1..%d bayt (B ve D icin, varsayilan %d)\n",
            BENCH_MAX_BUF, BENCH_DEFAULT_BUF);
}

/* mycat_bench -m A|B|C|D [-b tampon] kaynak hedef */
int builtin_mycat_bench(int argc, char **argv)
{
    char method = 0;
    long bufsize = BENCH_DEFAULT_BUF;
    const char *src = NULL, *dst = NULL;
    int rc, i;
    long long copied = 0;

    /* Argumanlari elle ayristir: -m Y, -b N, sonra kaynak ve hedef. */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-m") == 0 && i + 1 < argc) {
            const char *m = argv[++i];
            if (strlen(m) != 1 || strchr("ABCD", m[0]) == NULL) {
                fprintf(stderr, "mycat_bench: gecersiz yontem: %s\n", m);
                bench_usage();
                return 1;
            }
            method = m[0];
        } else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            char *end;
            errno = 0;
            bufsize = strtol(argv[++i], &end, 10);
            if (errno != 0 || *end != '\0' || end == argv[i] ||
                bufsize < 1 || bufsize > BENCH_MAX_BUF) {
                fprintf(stderr, "mycat_bench: gecersiz tampon boyutu: %s\n",
                        argv[i]);
                bench_usage();
                return 1;
            }
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "mycat_bench: bilinmeyen ya da eksik secenek: %s\n",
                    argv[i]);
            bench_usage();
            return 1;
        } else if (src == NULL) {
            src = argv[i];
        } else if (dst == NULL) {
            dst = argv[i];
        } else {
            fprintf(stderr, "mycat_bench: fazla arguman: %s\n", argv[i]);
            bench_usage();
            return 1;
        }
    }
    if (method == 0 || src == NULL || dst == NULL) {
        bench_usage();
        return 1;
    }

    if (same_file(src, dst)) {
        fprintf(stderr, "mycat_bench: kaynak ve hedef ayni dosya: %s\n", dst);
        return 1;
    }

    if (method == 'A' || method == 'B')
        rc = run_syscall_method(method, src, dst, (size_t)bufsize, &copied);
    else
        rc = run_stdio_method(method, src, dst, (size_t)bufsize, &copied);

    if (rc == 0) {
        if (method == 'B' || method == 'D')
            printf("yontem %c (tampon %ld bayt): %lld bayt kopyalandi\n",
                   method, bufsize, copied);
        else
            printf("yontem %c: %lld bayt kopyalandi\n", method, copied);
    }
    return rc;
}
