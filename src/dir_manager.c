/*
 * Sorumlu: Ogrenci 2 (Burak)
 * TODO: myls -F (lstat ve dosya turu sonekleri)
 *       mydu (iteratif gezinme, (st_dev, st_ino) takibi, -n secenegi)
 */
#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dir_manager.h"

static int compare_names(const void *left, const void *right)
{
    const char *const *a = left;
    const char *const *b = right;

    return strcmp(*a, *b);
}

int builtin_myls(int argc, char **argv)
{
    if (argc > 2) {
        fprintf(stderr, "kullanim: myls [dizin]\n");
        return 1;
    }

    const char *path = argc == 2 ? argv[1] : ".";
    DIR *dir = opendir(path);
    if (dir == NULL) {
        perror(path);
        return 1;
    }

    char **names = NULL;
    size_t count = 0;
    size_t capacity = 0;
    int status = 0;

    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(dir);
        if (entry == NULL) {
            if (errno != 0) {
                perror(path);
                status = 1;
            }
            break;
        }

        if (count == capacity) {
            if (capacity > SIZE_MAX / sizeof *names / 2) {
                fprintf(stderr, "myls: %s: cok fazla dizin girdisi\n", path);
                status = 1;
                break;
            }

            size_t new_capacity = capacity == 0 ? 16 : capacity * 2;
            char **new_names = realloc(names, new_capacity * sizeof *names);
            if (new_names == NULL) {
                perror("myls: realloc");
                status = 1;
                break;
            }

            names = new_names;
            capacity = new_capacity;
        }

        names[count] = strdup(entry->d_name);
        if (names[count] == NULL) {
            perror("myls: strdup");
            status = 1;
            break;
        }

        ++count;
    }

    if (closedir(dir) == -1) {
        perror(path);
        status = 1;
    }

    if (status == 0) {
        if (count > 1)
            qsort(names, count, sizeof *names, compare_names);

        for (size_t i = 0; i < count; ++i) {
            if (puts(names[i]) == EOF) {
                perror("myls: stdout");
                status = 1;
                break;
            }
        }

        if (status == 0 && fflush(stdout) == EOF) {
            perror("myls: stdout");
            status = 1;
        }
    }

    for (size_t i = 0; i < count; ++i)
        free(names[i]);
    free(names);

    return status;
}

int builtin_mydu(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    fprintf(stderr, "mydu: henuz yazilmadi\n");
    return 1;
}