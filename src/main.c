/*
 * Program giris noktasi: etkilesimli mini-shell dongusunu baslatir.
 * Ortak dosya (iskelet: Utku).
 */
#include "shell.h"

/* Kabuk dongusunu calistirir; "exit" veya EOF gelince 0 ile cikar. */
int main(void)
{
    shell_loop();
    return 0;
}
