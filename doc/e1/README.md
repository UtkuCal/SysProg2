# E1 - Redirection order and file-descriptor experiment (RQ1, H4)

## Method
- **Independent variable:** Redirection operators and their left-to-right ordering (`>`, `>>`, `<`, `2>`, `2>&1`, `N>`), especially the ordering pair `> out.txt 2>&1` (S04) vs. `2>&1 > out.txt` (S05) and multiple outputs `> a.txt > b.txt` (S07).
- **Measured outcomes:** Actual destination of `stdout`, actual destination of `stderr` (distinguishing original `fd 1`, original `fd 2`, and target files), exact file contents, and pass/fail verification against POSIX left-to-right semantics.
- **Controlled variables:**
  - Same compiled `./minishell` binary and environment (`ortam.txt`).
  - Same base command (`ls var_dosya yok_dosya`) and fixture directory contents (`var_dosya` exists, `yok_dosya` does not) across S01–S06 so both `stdout` and `stderr` are guaranteed to be produced in every run.
  - Each scenario executes inside a fresh temporary directory (`mktemp -d`), cleaned up automatically at exit.
  - `LC_ALL=C` keeps diagnostic messages deterministic and locale-independent.
  - Parent `minishell` `stdout` and `stderr` are captured into separate files (`raw_stdout.txt` and `raw_stderr.txt`), directly demonstrating that in `2>&1 > out.txt` (S05), child `stderr` is duplicated onto `minishell`'s original `fd 1` (`stdout`) before `fd 1` is redirected to `out.txt`.

## Artifacts
- `run_e1.sh`: Reproducible experiment runner that executes all 10 scenarios and regenerates the outputs.
- `ortam.txt`: Environment metadata, compiler, git commit hash, and `minishell` SHA-256 hash.
- `results.csv`: Structured per-case results (targets, terminal captures, file contents, verification status).
- `table.md`: Formatted Markdown table summarizing all scenarios (basis for Table 1 in the report).
- `raw/`: Raw captured `stdout`, prompt-stripped `stdout`, `stderr`, and file summaries for each scenario (`S01.txt`–`S10.txt`).

## Reproduction
From the repository root:

```bash
make
bash doc/e1/run_e1.sh
```
