/*
 * Sorumlu: Ogrenci 1 (Ahmet)
 * Mini-shell ana dongusu ve dis komut calistirma.
 * TODO: tirnak destegi, yonlendirme ayiklama, builtin'leri child'da calistirma.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.h"

/* Satiri bosluk/tab karakterlerine gore parcalar; arguman sayisini doner.
 * MAX_ARGS asilirsa -1 doner. */
static int tokenize_line(char *buf, char **argv, int max_args)
{
    int argc = 0;
    char *saveptr = NULL;
    char *tok = strtok_r(buf, " \t\r\n", &saveptr);

    while (tok != NULL) {
        if (argc >= max_args) {
            fprintf(stderr, "minishell: cok fazla arguman (en fazla %d)\n",
                    max_args);
            return -1;
        }
        argv[argc++] = tok;
        tok = strtok_r(NULL, " \t\r\n", &saveptr);
    }
    argv[argc] = NULL;
    return argc;
}

int shell_execute_line(const char *line)
{
    char *copy;
    char *argv[MAX_ARGS + 1];
    int argc;
    pid_t pid;
    int status = 0;
    pid_t waited;

    if (line == NULL)
        return 0;

    copy = strdup(line);
    if (copy == NULL) {
        perror("strdup");
        return 1;
    }

    argc = tokenize_line(copy, argv, MAX_ARGS);
    if (argc <= 0) {
        free(copy);
        return (argc < 0) ? 1 : 0;
    }

    fflush(stdout);
    fflush(stderr);

    pid = fork();
    if (pid < 0) {
        perror("fork");
        free(copy);
        return 1;
    }

    if (pid == 0) {
        execvp(argv[0], argv);
        perror(argv[0]);
        _exit(127);
    }

    do {
        waited = waitpid(pid, &status, 0);
    } while (waited == -1 && errno == EINTR);

    free(copy);

    if (waited == -1) {
        perror("waitpid");
        return 1;
    }

    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);
    return 1;
}

void shell_loop(void)
{
    char line[4096];

    for (;;) {
        printf("minishell$ ");
        fflush(stdout);
        if (fgets(line, sizeof line, stdin) == NULL) {
            putchar('\n');
            break;                       /* EOF (Ctrl-D) */
        }
        line[strcspn(line, "\n")] = '\0';
        if (strcmp(line, "exit") == 0)
            break;
        shell_execute_line(line);
    }
}
