/*
 * Sorumlu: Ogrenci 3 (Utku)
 * TODO: link/symlink/readlink/chmod/umask/unlink ve 4 yontemli benchmark.
 */
#include <stdio.h>
#include "file_ops.h"

#define NOT_YET(name)                                         \
    int builtin_##name(int argc, char **argv)                 \
    {                                                         \
        (void)argc; (void)argv;                               \
        fprintf(stderr, #name ": henuz yazilmadi\n");         \
        return 1;                                             \
    }

NOT_YET(mylink)
NOT_YET(mysymlink)
NOT_YET(myreadlink)
NOT_YET(mychmod)
NOT_YET(myumask)
NOT_YET(myunlink)
NOT_YET(mycat_bench)
