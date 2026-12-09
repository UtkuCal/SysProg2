/*
 * Yonlendirme modulu: >, >>, <, N> (2> dahil) ve N>&M (2>&1 dahil)
 * yonlendirme veri yapilari ve cocuk surecte uygulama arayuzu.
 * Sorumlu: Ogrenci 1 (Ahmet)
 */

#ifndef REDIRECTION_H
#define REDIRECTION_H

typedef enum {
    REDIR_OUT,      /* >    */
    REDIR_APPEND,   /* >>   */
    REDIR_IN,       /* <    */
    REDIR_FD_OUT,   /* N>  (2> dahil) */
    REDIR_DUP       /* N>&M (2>&1)    */
} redir_type;

typedef struct {
    redir_type type;
    int fd;          /* hedef fd (0, 1, 2, 3, 9 ...) */
    int dup_from;    /* REDIR_DUP icin kaynak fd */
    char *path;      /* dosya adi (REDIR_DUP'ta NULL) */
} redirection;

/*
 * Yonlendirmeleri cocuk surecinde, builtin/execvp oncesinde soldan saga
 * uygular. Basarida 0, hata durumunda -1 doner.
 */
int apply_redirections(const redirection *r, int count);

#endif
