#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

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

typedef struct {
    char **paths;
    size_t count;
    size_t capacity;
    size_t next;
} DirectoryQueue;

/* Basariliysa verilen yolun sahipligi kuyruga gecer. */
static int du_enqueue(DirectoryQueue *queue, char *path)
{
    if (queue->count == queue->capacity) {
        if (queue->capacity > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }

        size_t new_capacity =
            (queue->capacity == 0) ? 16 : queue->capacity * 2;

        if (new_capacity > SIZE_MAX / sizeof(*queue->paths)) {
            errno = EOVERFLOW;
            return -1;
        }

        char **new_paths = realloc(
            queue->paths, new_capacity * sizeof(*queue->paths));

        if (new_paths == NULL) {
            return -1;
        }

        queue->paths = new_paths;
        queue->capacity = new_capacity;
    }

    queue->paths[queue->count++] = path;
    return 0;
}

static char *du_join_path(const char *directory, const char *name)
{
    size_t directory_len = strlen(directory);
    size_t name_len = strlen(name);

    if (directory_len > SIZE_MAX - 2 ||
        name_len > SIZE_MAX - directory_len - 2) {
        errno = EOVERFLOW;
        return NULL;
    }

    size_t size = directory_len + name_len + 2;
    char *path = malloc(size);

    if (path == NULL) {
        return NULL;
    }

    const char *separator =
        (directory_len > 0 && directory[directory_len - 1] == '/')
        ? "" : "/";

    snprintf(path, size, "%s%s%s", directory, separator, name);
    return path;
}

typedef struct {
    dev_t device;
    ino_t inode;
} InodeKey;

typedef struct {
    InodeKey *items;
    size_t count;
    size_t capacity;
} InodeSet;

/*
 * Yeni kayit: 1
 * Daha once gorulmus: 0
 * Bellek veya kapasite hatasi: -1
 */
static int du_track_inode(InodeSet *set, dev_t device, ino_t inode)
{
    for (size_t i = 0; i < set->count; ++i) {
        if (set->items[i].device == device &&
            set->items[i].inode == inode) {
            return 0;
        }
    }

    if (set->count == set->capacity) {
        if (set->capacity > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }

        size_t new_capacity =
            (set->capacity == 0) ? 16 : set->capacity * 2;

        if (new_capacity > SIZE_MAX / sizeof(*set->items)) {
            errno = EOVERFLOW;
            return -1;
        }

        InodeKey *new_items = realloc(
            set->items, new_capacity * sizeof(*set->items));

        if (new_items == NULL) {
            return -1;
        }

        set->items = new_items;
        set->capacity = new_capacity;
    }

    set->items[set->count].device = device;
    set->items[set->count].inode = inode;
    set->count++;

    return 1;
}

int builtin_mydu(int argc, char **argv)
{
    if (argc < 1 || argc > 3) {
        fprintf(stderr, "Kullanim: mydu [-n] [dizin]\n");
        return 1;
    }

    int track_hardlinks = 1;
    int arg_index = 1;
    const char *root = ".";

    if (arg_index < argc && strcmp(argv[arg_index], "-n") == 0) {
        track_hardlinks = 0;
        arg_index++;
    }

    if (arg_index < argc) {
        /*
         * Secenekler dizinden once gelmeli.
         * '-' ile baslayan dizinler ./-dizin seklinde verilebilir.
         */
        if (argv[arg_index][0] == '-') {
            fprintf(stderr, "Kullanim: mydu [-n] [dizin]\n");
            return 1;
        }

        root = argv[arg_index];
        arg_index++;
    }

    if (arg_index != argc) {
        fprintf(stderr, "Kullanim: mydu [-n] [dizin]\n");
        return 1;
    }

    struct stat root_info;

    if (lstat(root, &root_info) == -1) {
        perror(root);
        return 1;
    }

    if (!S_ISDIR(root_info.st_mode)) {
        fprintf(stderr, "mydu: %s: dizin degil\n", root);
        return 1;
    }

    DirectoryQueue queue = {0};
    InodeSet seen_files = {0};
    InodeSet seen_directories = {0};

    DIR *directory = NULL;
    uintmax_t total = 0;
    int result = 0;

    /* Dizin takibi -n seceneginde de acik kalir. */
    if (du_track_inode(&seen_directories,
                       root_info.st_dev, root_info.st_ino) == -1) {
        perror("mydu: dizin inode takibi");
        result = 1;
        goto cleanup;
    }

    char *root_copy = strdup(root);

    if (root_copy == NULL) {
        perror("mydu: strdup");
        result = 1;
        goto cleanup;
    }

    if (du_enqueue(&queue, root_copy) == -1) {
        perror("mydu: kuyruk");
        free(root_copy);
        result = 1;
        goto cleanup;
    }

    while (queue.next < queue.count) {
        size_t current_index = queue.next++;
        const char *current_path = queue.paths[current_index];
        struct stat directory_info;

        if (lstat(current_path, &directory_info) == -1) {
            perror(current_path);
            result = 1;
        } else if (!S_ISDIR(directory_info.st_mode)) {
            fprintf(stderr, "mydu: %s: dizin degil\n", current_path);
            result = 1;
        } else {
            directory = opendir(current_path);

            if (directory == NULL) {
                perror(current_path);
                result = 1;
            } else {
                for (;;) {
                    errno = 0;
                    struct dirent *entry = readdir(directory);

                    if (entry == NULL) {
                        if (errno != 0) {
                            perror(current_path);
                            result = 1;
                        }

                        break;
                    }

                    if (strcmp(entry->d_name, ".") == 0 ||
                        strcmp(entry->d_name, "..") == 0) {
                        continue;
                    }

                    char *entry_path = du_join_path(
                        current_path, entry->d_name);

                    if (entry_path == NULL) {
                        perror("mydu: yol olusturma");
                        result = 1;
                        goto cleanup;
                    }

                    struct stat info;

                    if (lstat(entry_path, &info) == -1) {
                        perror(entry_path);
                        free(entry_path);
                        result = 1;
                        continue;
                    }

                    if (S_ISREG(info.st_mode)) {
                        if (info.st_size < 0) {
                            fprintf(stderr,
                                    "mydu: %s: gecersiz dosya boyutu\n",
                                    entry_path);
                            free(entry_path);
                            result = 1;
                            continue;
                        }

                        /*
                         * Varsayilan: hard link'li dosyayi bir kez say.
                         * -n: dosya inode takibini atla, her ismi say.
                         */
                        if (track_hardlinks && info.st_nlink > 1) {
                            int tracked = du_track_inode(
                                &seen_files, info.st_dev, info.st_ino);

                            if (tracked == -1) {
                                perror("mydu: dosya inode takibi");
                                free(entry_path);
                                result = 1;
                                goto cleanup;
                            }

                            if (tracked == 0) {
                                free(entry_path);
                                continue;
                            }
                        }

                        uintmax_t file_size = (uintmax_t)info.st_size;

                        if (file_size > UINTMAX_MAX - total) {
                            fprintf(stderr,
                                    "mydu: %s: toplam boyut tasmasi\n",
                                    entry_path);
                            free(entry_path);
                            result = 1;
                            goto cleanup;
                        }

                        total += file_size;
                    } else if (S_ISDIR(info.st_mode)) {
                        /*
                         * Ayni dizinin tekrar kuyruga girmesini onle.
                         * Bu kontrol -n seceneginden etkilenmez.
                         */
                        int tracked = du_track_inode(
                            &seen_directories, info.st_dev, info.st_ino);

                        if (tracked == -1) {
                            perror("mydu: dizin inode takibi");
                            free(entry_path);
                            result = 1;
                            goto cleanup;
                        }

                        if (tracked == 0) {
                            free(entry_path);
                            continue;
                        }

                        if (du_enqueue(&queue, entry_path) == -1) {
                            perror("mydu: kuyruk");
                            free(entry_path);
                            result = 1;
                            goto cleanup;
                        }

                        /* Yol artik kuyrugun sorumlulugunda. */
                        continue;
                    }

                    /* Symlink ve diger dosya turleri sayilmaz. */
                    free(entry_path);
                }

                int close_result = closedir(directory);
                directory = NULL;

                if (close_result == -1) {
                    perror(current_path);
                    result = 1;
                }
            }
        }

        free(queue.paths[current_index]);
        queue.paths[current_index] = NULL;
    }

    if (result != 0) {
        fprintf(stderr,
                "mydu: hatalar nedeniyle toplam eksik olabilir\n");
    }

    if (printf("%ju bayt (%.2f KiB, %.2f MiB)\n",
               total,
               (double)total / 1024.0,
               (double)total / (1024.0 * 1024.0)) < 0) {
        perror("mydu: cikti");
        result = 1;
    }

cleanup:
    if (directory != NULL) {
        if (closedir(directory) == -1) {
            perror("mydu: closedir");
            result = 1;
        }
    }

    free_names(queue.paths, queue.count);
    free(seen_files.items);
    free(seen_directories.items);

    return result;
}