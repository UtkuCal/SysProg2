/*
 * Mini-shell modulu: etkilesimli komut dongusu, tirnak ve yonlendirme
 * destekli satir ayristirma ile builtin/dis komut calistirma arayuzu.
 * Sorumlu: Ogrenci 1 (Ahmet)
 */

#ifndef SHELL_H
#define SHELL_H

#define MAX_ARGS 128

/*
 * Etkilesimli ana donguyu calistirir; "exit" komutu veya EOF (Ctrl-D)
 * geldiginde doner.
 */
void shell_loop(void);

/*
 * Tek bir komut satirini ayristirip cocuk surecte calistirir.
 * Son komutun cikis kodunu (komut yoksa 127, izin hatasinda 126) doner.
 */
int shell_execute_line(const char *line);

#endif
