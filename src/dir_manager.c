#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dir_manager.h"

static int compare_names(const void *left, const void *right)
{
    const char *const *name_left = left;
    const char *const *name_right = right;

    return strcmp(*name_left, *name_right);
}

static void free_names(char **names, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        free(names[i]);
    }

    free(names);
}

int builtin_myls(int argc, char **argv)
{
    if (argc < 1 || argc > 2) {
        fprintf(stderr, "Kullanim: myls [dizin]\n");
        return 1;
    }

    const char *path = (argc == 2) ? argv[1] : ".";
    DIR *directory = opendir(path);

    if (directory == NULL) {
        perror(path);
        return 1;
    }

    char **names = NULL;
    size_t count = 0;
    size_t capacity = 0;
    int result = 1;

    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(directory);

        if (entry == NULL) {
            if (errno != 0) {
                perror(path);
                goto cleanup;
            }

            break;
        }

        if (count == capacity) {
            if (capacity > SIZE_MAX / 2) {
                fprintf(stderr, "myls: isim dizisi cok buyuk\n");
                goto cleanup;
            }

            size_t new_capacity = (capacity == 0) ? 16 : capacity * 2;

            if (new_capacity > SIZE_MAX / sizeof(*names)) {
                fprintf(stderr, "myls: isim dizisi cok buyuk\n");
                goto cleanup;
            }

            char **new_names = realloc(
                names, new_capacity * sizeof(*names));

            if (new_names == NULL) {
                perror("myls: realloc");
                goto cleanup;
            }

            names = new_names;
            capacity = new_capacity;
        }

        names[count] = strdup(entry->d_name);

        if (names[count] == NULL) {
            perror("myls: strdup");
            goto cleanup;
        }

        count++;
    }

    /* Yazdirmaya baslamadan once dizin kaynagini kapat. */
    int close_result = closedir(directory);
    directory = NULL;

    if (close_result == -1) {
        perror(path);
        goto cleanup;
    }

    if (count > 1) {
        qsort(names, count, sizeof(*names), compare_names);
    }

    for (size_t i = 0; i < count; ++i) {
        if (puts(names[i]) == EOF) {
            perror("myls: cikti");
            goto cleanup;
        }
    }

    result = 0;

cleanup:
    if (directory != NULL) {
        if (closedir(directory) == -1) {
            perror(path);
            result = 1;
        }
    }

    free_names(names, count);
    return result;
}

int builtin_mydu(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    fprintf(stderr, "mydu: henuz yazilmadi\n");
    return 1;
}