/*
 * Sorumlu: Ogrenci 1 (Ahmet)
 * Mini-shell ana dongusu, tirnak ve yonlendirme destekli tokenizer,
 * builtin ve dis komut calistirma.
 * TODO: 2>, 2>&1, N> yonlendirmeleri.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "builtins.h"
#include "redirection.h"
#include "shell.h"

#define MAX_TOKENS 256
#define MAX_REDIRS 64

typedef enum {
    TOK_WORD,
    TOK_REDIR_OUT,     /* >  */
    TOK_REDIR_APPEND,  /* >> */
    TOK_REDIR_IN       /* <  */
} token_kind;

typedef struct {
    token_kind kind;
    char *text;
} token;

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

/* Satiri karakter karakter token'lara ayirir.
 * Tirnak disindaki >, >>, < ayri operator token'i olur; tirnak icindekiler
 * normal kelime (TOK_WORD) olarak kalir.
 * Hata durumunda (kapanmamis tirnak veya token siniri asimi) -1 doner. */
static int tokenize_line(const char *line, char *out_buf,
                         token *tokens, int max_tokens)
{
    int ntok = 0;
    const char *src = line;
    char *dst = out_buf;

    while (*src != '\0') {
        char quote = '\0';

        while (is_space_char(*src))
            src++;

        if (*src == '\0')
            break;

        if (ntok >= max_tokens) {
            fprintf(stderr, "minishell: cok fazla token (en fazla %d)\n",
                    max_tokens);
            return -1;
        }

        if (*src == '>') {
            if (src[1] == '>') {
                tokens[ntok].kind = TOK_REDIR_APPEND;
                tokens[ntok].text = NULL;
                ntok++;
                src += 2;
            } else {
                tokens[ntok].kind = TOK_REDIR_OUT;
                tokens[ntok].text = NULL;
                ntok++;
                src++;
            }
            continue;
        }

        if (*src == '<') {
            tokens[ntok].kind = TOK_REDIR_IN;
            tokens[ntok].text = NULL;
            ntok++;
            src++;
            continue;
        }

        tokens[ntok].kind = TOK_WORD;
        tokens[ntok].text = dst;
        ntok++;

        while (*src != '\0') {
            if (quote != '\0') {
                if (*src == quote) {
                    quote = '\0';
                    src++;
                } else {
                    *dst++ = *src++;
                }
            } else {
                if (is_space_char(*src) || *src == '>' || *src == '<')
                    break;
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

    return ntok;
}

/* Token dizisini argv ve yonlendirme listesine ayirir; sozdizimi hatasinda -1 doner. */
static int parse_tokens(const token *tokens, int ntok,
                        char **argv, int max_args, int *argc_out,
                        redirection *redirs, int max_redirs,
                        int *redir_count_out)
{
    int argc = 0;
    int rc = 0;

    for (int i = 0; i < ntok; i++) {
        if (tokens[i].kind == TOK_WORD) {
            if (argc >= max_args) {
                fprintf(stderr, "minishell: cok fazla arguman (en fazla %d)\n",
                        max_args);
                return -1;
            }
            argv[argc++] = tokens[i].text;
            continue;
        }

        if (i + 1 >= ntok) {
            fprintf(stderr,
                    "minishell: sozdizimi hatasi: yonlendirme icin dosya adi eksik\n");
            return -1;
        }
        if (tokens[i + 1].kind != TOK_WORD) {
            fprintf(stderr,
                    "minishell: sozdizimi hatasi: beklenmeyen yonlendirme operatoru\n");
            return -1;
        }
        if (rc >= max_redirs) {
            fprintf(stderr, "minishell: cok fazla yonlendirme (en fazla %d)\n",
                    max_redirs);
            return -1;
        }

        redirection *r = &redirs[rc++];
        r->dup_from = -1;
        r->path = tokens[i + 1].text;

        switch (tokens[i].kind) {
        case TOK_REDIR_OUT:
            r->type = REDIR_OUT;
            r->fd = STDOUT_FILENO;
            break;
        case TOK_REDIR_APPEND:
            r->type = REDIR_APPEND;
            r->fd = STDOUT_FILENO;
            break;
        case TOK_REDIR_IN:
            r->type = REDIR_IN;
            r->fd = STDIN_FILENO;
            break;
        case TOK_WORD:
            break;
        }
        i++;
    }

    if (argc == 0 && rc > 0) {
        fprintf(stderr, "minishell: sozdizimi hatasi: komut eksik\n");
        return -1;
    }

    argv[argc] = NULL;
    *argc_out = argc;
    *redir_count_out = rc;
    return 0;
}

int shell_execute_line(const char *line)
{
    char *out_buf;
    token tokens[MAX_TOKENS];
    char *argv[MAX_ARGS + 1];
    redirection redirs[MAX_REDIRS];
    int ntok;
    int argc = 0;
    int redir_count = 0;
    builtin_fn fn;
    pid_t pid;
    int status = 0;
    pid_t waited;

    if (line == NULL)
        return 0;

    out_buf = malloc(strlen(line) * 2 + 1);
    if (out_buf == NULL) {
        perror("malloc");
        return 1;
    }

    ntok = tokenize_line(line, out_buf, tokens, MAX_TOKENS);
    if (ntok <= 0) {
        free(out_buf);
        return (ntok < 0) ? 1 : 0;
    }

    if (parse_tokens(tokens, ntok, argv, MAX_ARGS, &argc,
                     redirs, MAX_REDIRS, &redir_count) == -1) {
        free(out_buf);
        return 1;
    }

    fn = builtin_lookup(argv[0]);

    fflush(stdout);
    fflush(stderr);

    pid = fork();
    if (pid < 0) {
        perror("fork");
        free(out_buf);
        return 1;
    }

    if (pid == 0) {
        if (redir_count > 0 && apply_redirections(redirs, redir_count) == -1) {
            fflush(stderr);
            _exit(1);
        }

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

    free(out_buf);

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
