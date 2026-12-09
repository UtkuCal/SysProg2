/*
 * Sorumlu: Ogrenci 1 (Ahmet)
 * Yonlendirmeleri (>, >>, <, 2>, 2>&1, N>) child surecinde soldan saga uygular.
 */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include "redirection.h"

/*
 * Yonlendirme dizisini soldan saga uygular: dosya yonlendirmelerinde
 * open + dup2 + close, N>&M yonlendirmesinde dup2(dup_from, fd) kullanir.
 * Basarida 0, hata durumunda perror/mesaj basip -1 doner.
 */
int apply_redirections(const redirection *r, int count)
{
    if (count > 0 && r == NULL)
        return -1;

    for (int i = 0; i < count; i++) {
        int fd = -1;
        int target_fd = r[i].fd;

        if (target_fd < 0) {
            fprintf(stderr, "minishell: gecersiz hedef fd: %d\n", target_fd);
            return -1;
        }

        if (r[i].type == REDIR_DUP) {
            if (r[i].dup_from < 0) {
                fprintf(stderr, "minishell: gecersiz kaynak fd: %d\n",
                        r[i].dup_from);
                return -1;
            }
            if (dup2(r[i].dup_from, target_fd) == -1) {
                perror("dup2");
                return -1;
            }
            continue;
        }

        switch (r[i].type) {
        case REDIR_OUT:
        case REDIR_FD_OUT:
            if (r[i].path == NULL)
                return -1;
            fd = open(r[i].path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            break;
        case REDIR_APPEND:
            if (r[i].path == NULL)
                return -1;
            fd = open(r[i].path, O_WRONLY | O_CREAT | O_APPEND, 0644);
            break;
        case REDIR_IN:
            if (r[i].path == NULL)
                return -1;
            fd = open(r[i].path, O_RDONLY);
            break;
        case REDIR_DUP:
            continue;
        }

        if (fd == -1) {
            perror(r[i].path);
            return -1;
        }

        if (fd != target_fd) {
            if (dup2(fd, target_fd) == -1) {
                perror(r[i].path);
                close(fd);
                return -1;
            }
            if (close(fd) == -1) {
                perror(r[i].path);
                return -1;
            }
        }
    }

    return 0;
}
