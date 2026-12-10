## [4.1] Design decisions: mini-shell and redirection

The mini-shell (`src/shell.c`, `src/redirection.c`) follows the POSIX `fork`/`execvp`/`waitpid` process model. `shell_loop()` reads commands into a 4096-byte buffer with `fgets()` and handles EOF and whitespace-tolerant `exit` in the parent process. Non-empty lines are executed by `shell_execute_line()`, which forks a child while the parent waits via `waitpid()` (retrying on `EINTR`) and decodes the exit code (`WEXITSTATUS` or `128 + WTERMSIG`).

Before `fork()`, `builtin_lookup()` checks whether `argv[0]` is a builtin. All builtins run inside the child so that redirections (e.g., `myls -F > list.txt`) alter only the child's descriptor table and never corrupt the parent shell's streams. As a direct trade-off, `myumask` changes do not persist in the parent and `cd` is omitted.

Parsing uses a single-pass character tokenizer writing into a `2 * strlen(line) + 1` heap buffer. Single (`'...'`) and double (`"..."`) quotes preserve internal whitespace and strip delimiters, whereas only unquoted operators (`>`, `>>`, `<`, `N>`, `N>>`, `N>&M`) become redirection tokens (`echo ">"` stays literal). `parse_tokens()` separates `argv` from the ordered `redirection` array and rejects syntax errors before `fork()`: unclosed quotes, missing filenames/fds, consecutive operators, missing commands, and limit overflows (128 args, 256 tokens, 64 redirections).

In the child, `apply_redirections()` runs left-to-right before builtin/`execvp`. File redirections use `open()` (mode `0644`, `O_TRUNC`/`O_APPEND`/`O_RDONLY`), `dup2(fd, target_fd)`, and `close(fd)` when `fd != target_fd` (preserving `fd` if `open()` already yields `target_fd`, as in `3>`). Duplications (`N>&M`) call `dup2(dup_from, fd)`. Errors exit via `_exit(1)` (redirection failure with `perror()`), `_exit(127)` (`ENOENT`: `command not found`), or `_exit(126)` (`EACCES`/other `execvp` failure with `perror()`). Before every `_exit()`, the child flushes `stdout`/`stderr`, closes redirected fds (`close_redirected_fds()`), and frees `out_buf`; Valgrind (`--leak-check=full --show-leak-kinds=all --track-fds=yes`) verified 0 leaks and 0 errors across all processes.

## [5.1] Experimental method: E1 (RQ1, H4)

Experiment E1 investigates RQ1 and H4 by testing how redirection operators and left-to-right ordering govern `stdout` and `stderr` targets.

- **Independent variable:** Redirection operators and ordering across 10 cases (`S01`–`S10`), contrasting `> out.txt 2>&1` (`S04`) against `2>&1 > out.txt` (`S05`), plus `>`, `2>`, `>>`, chained `>`, `3>`, `9>`, and `<`.
- **Measured outcomes:** Actual `stdout` target, `stderr` target, and output file contents.
- **Controlled conditions, data, and verification:** `doc/e1/run_e1.sh` ran one `./minishell` binary (commit `5cfc0af`, GCC 15.2.0) under `LC_ALL=C` in fresh `mktemp -d` directories. `S01`–`S06` ran `ls var_dosya yok_dosya` (one existing, one missing file) to emit both streams; `S06` pre-seeded `header`, and `S10` used a two-line `input.txt`. Parent `stdout` and `stderr` were captured separately and verified with automated `grep`/`cmp` checks (`doc/e1/results.csv`).
- **Environment:** Ubuntu 26.04.1 LTS (OrbStack Linux 7.2.12, `aarch64`, 9 cores, `/tmp` on `tmpfs`). Since E1 measures deterministic functional behavior rather than execution time, hardware and virtualization do not affect the outcomes.

## [6.1] Results: E1

All 10 scenarios passed (`10/10` verified). Table 1 summarizes observed targets and file contents (`<err>` abbreviates `ls: cannot access 'yok_dosya': No such file or directory`).

**Table 1.** Effect of redirection operators and order on `stdout` and `stderr` targets (E1, `LC_ALL=C`).

| Case | Command | `stdout` target | `stderr` target | File contents | Verified |
|---|---|---|---|---|:---:|
| S01 | `ls var_dosya yok_dosya` | terminal (`fd 1`) | terminal (`fd 2`) | — | yes |
| S02 | `ls var_dosya yok_dosya > out.txt` | `out.txt` | terminal (`fd 2`) | `var_dosya` | yes |
| S03 | `ls var_dosya yok_dosya 2> err.txt` | terminal (`fd 1`) | `err.txt` | `<err>` | yes |
| S04 | `ls var_dosya yok_dosya > out.txt 2>&1` | `out.txt` | `out.txt` | `<err>` \| `var_dosya` | yes |
| S05 | `ls var_dosya yok_dosya 2>&1 > out.txt` | `out.txt` | terminal (orig. `fd 1`) | `var_dosya` | yes |
| S06 | `ls var_dosya yok_dosya >> out.txt 2>&1` | `out.txt` (append) | `out.txt` (append) | `header` \| `<err>` \| `var_dosya` | yes |
| S07 | `echo merhaba > a.txt > b.txt` | `b.txt` (`a.txt` empty) | terminal (`fd 2`) | `a.txt`: empty; `b.txt`: `merhaba` | yes |
| S08 | `sh -c 'echo merhaba >&3' 3> out3.txt` | `fd 3` → `out3.txt` | terminal (`fd 2`) | `merhaba` | yes |
| S09 | `sh -c 'echo dokuz >&9' 9> out9.txt` | `fd 9` → `out9.txt` | terminal (`fd 2`) | `dokuz` | yes |
| S10 | `cat < input.txt > out.txt` | `out.txt` (`stdin` ← `input.txt`) | terminal (`fd 2`) | `satir1` \| `satir2` | yes |

Table 1 confirms independent `fd 1`/`fd 2` routing (`S01`–`S03`) and demonstrates the order effect between `S04` and `S05`: `S04` wrote both `var_dosya` and `<err>` into `out.txt` with empty terminal captures, whereas `S05` placed only `var_dosya` in `out.txt` and sent `<err>` to captured original `fd 1` (`raw_stdout.txt`), leaving `raw_stderr.txt` empty. `S06` preserved `header` while appending both streams, `S07` truncated `a.txt` to 0 bytes before writing `b.txt`, `S08`–`S09` verified `3>` and `9>`, and `S10` reproduced `input.txt` identically.

## [7.1] Discussion: H4

**Hypothesis H4 is supported** (`10/10` verified). The `S04`–`S05` divergence follows directly from kernel descriptor semantics: `dup2(1, 2)` makes `fd 2` refer to the same open file description that `fd 1` refers to at that moment, rather than creating a live alias of `fd 1`. In `S04`, `> out.txt` updates `fd 1` first so `dup2(1, 2)` also binds `fd 2` to `out.txt`. In `S05`, `dup2(1, 2)` binds `fd 2` to the inherited terminal `fd 1` before `> out.txt` reassigns `fd 1`—empirically confirmed by `<err>` arriving on `raw_stdout.txt` instead of `raw_stderr.txt` (unlike `S02`).

**Limitations:** Only one command per line is supported (no `|`, `&`, `&&`, `||`, `;`, `$VAR`, wildcards, or `\` escapes); child execution prevents persistent `myumask` and `cd`; fixed caps apply (4095-byte lines, 128 args, 256 tokens, 64 redirections); and E1 tests functional behavior rather than latency.
