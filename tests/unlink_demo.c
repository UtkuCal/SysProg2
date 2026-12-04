/*
 * Sorumlu: Ogrenci 3 (Utku)
 * unlink() + acik dosya tanimlayicisi (fd) demosu.
 *
 * Gosterilen: unlink() dosyanin ADINI dizinden siler; ancak dosya acik
 * bir fd uzerinden kullanilmaya devam edebilir. Inode ve veri, son
 * close() cagrisiyla serbest birakilir.
 *
 * Derleme: gcc -std=c11 -Wall -Wextra -Wpedantic -D_POSIX_C_SOURCE=200809L \
 *              tests/unlink_demo.c -o unlink_demo
 * Kullanim: ./unlink_demo [dosya_adi]   (varsayilan: unlink_demo.tmp)
 * Cikis kodu: 0 = tum adimlar beklendigi gibi (PASS), 1 = hata (FAIL)
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char MESSAGE[] = "unlink sonrasi da okunabilen veri\n";

int main(int argc, char **argv)
{
    const char *path = (argc > 1) ? argv[1] : "unlink_demo.tmp";
    char buf[sizeof MESSAGE];
    struct stat st;
    ssize_t n;
    int fd;

    /* 1) Dosyayi olustur, veriyi yaz. O_EXCL: var olan bir dosyanin
     *    yanlislikla silinmesini engeller. */
    fd = open(path, O_RDWR | O_CREAT | O_EXCL, 0644);
    if (fd == -1) {
        fprintf(stderr, "FAIL: %s olusturulamadi: %s\n", path, strerror(errno));
        return 1;
    }
    n = write(fd, MESSAGE, sizeof MESSAGE - 1);
    if (n != (ssize_t)(sizeof MESSAGE - 1)) {
        fprintf(stderr, "FAIL: yazma hatasi\n");
        close(fd);
        unlink(path);
        return 1;
    }
    printf("1) %s olusturuldu ve %zd bayt yazildi (fd=%d)\n", path, n, fd);

    /* 2) Adi dizinden sil. */
    if (unlink(path) == -1) {
        fprintf(stderr, "FAIL: unlink(%s): %s\n", path, strerror(errno));
        close(fd);
        return 1;
    }
    printf("2) unlink(%s) basarili\n", path);

    /* 3) Isim artik dizinde yok: stat() ENOENT ile basarisiz olmali. */
    if (stat(path, &st) == 0 || errno != ENOENT) {
        fprintf(stderr, "FAIL: %s hala dizinde gorunuyor\n", path);
        close(fd);
        return 1;
    }
    printf("3) stat(%s): %s -> isim dizinde YOK\n", path, strerror(ENOENT));

    /* 4) Ama acik fd hala gecerli: inode yasiyor, link sayisi 0. */
    if (fstat(fd, &st) == -1) {
        fprintf(stderr, "FAIL: fstat: %s\n", strerror(errno));
        close(fd);
        return 1;
    }
    printf("4) fstat(fd): inode=%lu, link sayisi=%lu, boyut=%lld bayt\n",
           (unsigned long)st.st_ino, (unsigned long)st.st_nlink,
           (long long)st.st_size);

    /* 5) Veriyi acik fd uzerinden bastan oku. */
    if (lseek(fd, 0, SEEK_SET) == -1) {
        fprintf(stderr, "FAIL: lseek: %s\n", strerror(errno));
        close(fd);
        return 1;
    }
    n = read(fd, buf, sizeof buf - 1);
    if (n != (ssize_t)(sizeof MESSAGE - 1)) {
        fprintf(stderr, "FAIL: okuma hatasi (%zd bayt)\n", n);
        close(fd);
        return 1;
    }
    buf[n] = '\0';
    if (strcmp(buf, MESSAGE) != 0) {
        fprintf(stderr, "FAIL: okunan veri farkli\n");
        close(fd);
        return 1;
    }
    printf("5) acik fd'den %zd bayt okundu: %s", n, buf);

    /* 6) Son close(): inode ve veri bloklari serbest birakilir. */
    if (close(fd) == -1) {
        fprintf(stderr, "FAIL: close: %s\n", strerror(errno));
        return 1;
    }
    printf("6) close(fd) -> son referans kapandi, alan serbest birakildi\n");

    printf("PASS: isim silindi ama veri acik fd uzerinden okunabildi\n");
    return 0;
}
