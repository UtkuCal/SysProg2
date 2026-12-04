/*
 * Sorumlu: Ogrenci 1 (Ahmet)
 * Mini-shell ana dongusu, tirnak destekli tokenizer, builtin ve dis komut calistirma.
 * TODO: yonlendirme ayiklama.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "builtins.h"
#include "shell.h"

static int is_space_char(char c)
{
    return (c == ' ' || c == '\t' || c == '\r' || c == '\n');
}

/* Satirin basindaki/sonundaki bosluklari yok sayarak "exit" olup olmadigini kontrol eder. */
static int is_exit_command(const char *line)
{
    const char *p = line;

    while (is_space_char(*p))
        p++;

    if (strncmp(p, "exit", 4) != 0)
        return 0;

    p += 4;
    while (is_space_char(*p))
        p++;

    return (*p == '\0');
}

/* Satiri tek/cift tirnak destekli olarak karakter karakter parcalar.
 * Arguman sayisini doner; kapanmamis tirnak veya MAX_ARGS asiminda -1 doner. */
static int tokenize_line(char *buf, char **argv, int max_args)
{
    int argc = 0;
    char *src = buf;
    char *dst = buf;

    while (*src != '\0') {
        char quote = '\0';

        while (is_space_char(*src))
            src++;

        if (*src == '\0')
            break;

        if (argc >= max_args) {
            fprintf(stderr, "minishell: cok fazla arguman (en fazla %d)\n",
                    max_args);
            return -1;
        }

        argv[argc++] = dst;

        while (*src != '\0') {
            if (quote != '\0') {
                if (*src == quote) {
                    quote = '\0';
                    src++;
                } else {
                    *dst++ = *src++;
                }
            } else {
                if (is_space_char(*src)) {
                    src++;
                    break;
                }
                if (*src == '"' || *src == '\'') {
                    quote = *src++;
                } else {
                    *dst++ = *src++;
                }
            }
        }

        if (quote != '\0') {
            fprintf(stderr, "minishell: kapanmamis tirnak\n");
            return -1;
        }

        *dst++ = '\0';
    }

    argv[argc] = NULL;
    return argc;
}

int shell_execute_line(const char *line)
{
    char *copy;
    char *argv[MAX_ARGS + 1];
    int argc;
    builtin_fn fn;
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

    fn = builtin_lookup(argv[0]);

    fflush(stdout);
    fflush(stderr);

    pid = fork();
    if (pid < 0) {
        perror("fork");
        free(copy);
        return 1;
    }

    if (pid == 0) {
        if (fn != NULL) {
            int rc = fn(argc, argv);
            fflush(stdout);
            fflush(stderr);
            _exit(rc);
        }

        execvp(argv[0], argv);
        if (errno == ENOENT) {
            fprintf(stderr, "minishell: %s: command not found\n", argv[0]);
            fflush(stderr);
            _exit(127);
        }
        perror(argv[0]);
        fflush(stderr);
        _exit(126);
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
        if (is_exit_command(line))
            break;
        shell_execute_line(line);
    }
}
