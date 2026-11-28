#ifndef SHELL_H
#define SHELL_H

/* Sorumlu: Ogrenci 1 (Ahmet) */

#define MAX_ARGS 128

/* Etkilesimli ana dongu; programdan cikarken doner. */
void shell_loop(void);

/* Tek bir komut satirini calistirir; son komutun exit kodunu doner. */
int shell_execute_line(const char *line);

#endif
