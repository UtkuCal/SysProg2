/*
 * Sorumlu: Ogrenci 1 (Ahmet)
 * Yonlendirmeleri (>, >>, <) child surecinde soldan saga uygular.
 * TODO: 2>, 2>&1, N> destegi.
 */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include "redirection.h"

int apply_redirections(const redirection *r, int count)
{
    if (count > 0 && r == NULL)
        return -1;

    for (int i = 0; i < count; i++) {
        int fd = -1;
        int target_fd = r[i].fd;

        switch (r[i].type) {
        case REDIR_OUT:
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
        case REDIR_FD_OUT:
        case REDIR_DUP:
            fprintf(stderr, "minishell: bu yonlendirme turu henuz desteklenmiyor\n");
            return -1;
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
