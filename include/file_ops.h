#ifndef FILE_OPS_H
#define FILE_OPS_H

/* Sorumlu: Ogrenci 3 (Utku) */

int builtin_mylink(int argc, char **argv);       /* mylink kaynak hedef      */
int builtin_mysymlink(int argc, char **argv);    /* mysymlink hedef link_adi */
int builtin_myreadlink(int argc, char **argv);   /* myreadlink link_adi      */
int builtin_mychmod(int argc, char **argv);      /* mychmod mod dosya        */
int builtin_myumask(int argc, char **argv);      /* myumask maske            */
int builtin_myunlink(int argc, char **argv);     /* myunlink dosya           */
int builtin_mycat_bench(int argc, char **argv);  /* mycat_bench -m Y -b N kaynak hedef */

#endif
