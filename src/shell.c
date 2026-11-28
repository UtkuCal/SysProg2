/*
 * Sorumlu: Ogrenci 1 (Ahmet)
 * TODO: tokenizer (tirnak destegi), yonlendirme ayiklama,
 *       fork/execvp/waitpid, builtin'leri de child'da calistirma.
 */
#include <stdio.h>
#include <string.h>
#include "shell.h"

int shell_execute_line(const char *line)
{
    (void)line;
    /* TODO */
    return 0;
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
