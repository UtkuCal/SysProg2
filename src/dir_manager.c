#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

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
    if (argc < 1 || argc > 3) {
        fprintf(stderr, "Kullanim: myls [-F] [dizin]\n");
        return 1;
    }

    int classify = 0;
    int arg_index = 1;
    const char *path = ".";

    if (arg_index < argc && strcmp(argv[arg_index], "-F") == 0) {
        classify = 1;
        arg_index++;
    }

    if (arg_index < argc) {
        path = argv[arg_index];
        arg_index++;
    }

    if (arg_index != argc) {
        fprintf(stderr, "Kullanim: myls [-F] [dizin]\n");
        return 1;
    }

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

    int close_result = closedir(directory);
    directory = NULL;

    if (close_result == -1) {
        perror(path);
        goto cleanup;
    }

    if (count > 1) {
        qsort(names, count, sizeof(*names), compare_names);
    }

    result = 0;

    for (size_t i = 0; i < count; ++i) {
        const char *suffix = "";

        if (classify) {
            size_t path_len = strlen(path);
            size_t name_len = strlen(names[i]);

            if (path_len > SIZE_MAX - 2 ||
                name_len > SIZE_MAX - path_len - 2) {
                fprintf(stderr, "myls: dosya yolu cok uzun\n");
                result = 1;
                goto cleanup;
            }

            size_t full_size = path_len + name_len + 2;
            char *full_path = malloc(full_size);

            if (full_path == NULL) {
                perror("myls: malloc");
                result = 1;
                goto cleanup;
            }

            const char *separator =
                (path_len > 0 && path[path_len - 1] == '/') ? "" : "/";

            snprintf(full_path, full_size, "%s%s%s",
                     path, separator, names[i]);

            struct stat info;

            if (lstat(full_path, &info) == -1) {
                perror(full_path);
                result = 1;
            } else if (S_ISDIR(info.st_mode)) {
                suffix = "/";
            } else if (S_ISLNK(info.st_mode)) {
                suffix = "@";
            } else if (S_ISREG(info.st_mode) &&
                       (info.st_mode &
                        (S_IXUSR | S_IXGRP | S_IXOTH))) {
                suffix = "*";
            }

            free(full_path);
        }

        if (printf("%s%s\n", names[i], suffix) < 0) {
            perror("myls: cikti");
            result = 1;
            goto cleanup;
        }
    }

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