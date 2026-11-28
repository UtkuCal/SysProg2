/*
 * Sorumlu: Ogrenci 2 (Burak)
 * TODO: myls -F (lstat, sirali cikti, strdup/free)
 *       mydu   (iteratif gezinme, (st_dev, st_ino) takibi, -n secenegi)
 */
#include <stdio.h>
#include "dir_manager.h"

int builtin_myls(int argc, char **argv)
{
    (void)argc; (void)argv;
    fprintf(stderr, "myls: henuz yazilmadi\n");
    return 1;
}

int builtin_mydu(int argc, char **argv)
{
    (void)argc; (void)argv;
    fprintf(stderr, "mydu: henuz yazilmadi\n");
    return 1;
}
