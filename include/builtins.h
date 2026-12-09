/*
 * Yerlesik komut arayuzu: ortak fonksiyon imzasi ve isimle arama.
 * Shell, builtin'i cocuk surecte cagirir; donus degeri cocugun cikis kodu olur.
 * Ortak dosya (iskelet: Utku).
 */
#ifndef BUILTINS_H
#define BUILTINS_H

/*
 * Tum yerlesik komutlar ayni imzayi kullanir:
 *   argv[0] komut adi, argv[argc] == NULL
 *   donus: 0 = basari, != 0 = hata (child'in exit kodu olur)
 */
typedef int (*builtin_fn)(int argc, char **argv);

/* Isme gore builtin arar; yoksa NULL doner. */
builtin_fn builtin_lookup(const char *name);

#endif
