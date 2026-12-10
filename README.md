# SysProg2 — Mini-Shell and File System Analysis Tool

SWE-301 System Programming, Term Project 2 (2026–2027 Fall) — Sakarya University

A mini-shell with I/O redirection and a set of file system analysis tools,
written in C (POSIX). No external libraries are used.

## Team and modules

| Member | Module | Files | Experiment |
|---|---|---|---|
| Ahmet Öztürk | Mini-shell and redirection | `src/shell.c`, `src/redirection.c` | E1 (RQ1, H4) |
| Muhammet Burak Özyurt | Directory and inode analysis | `src/dir_manager.c` | E2 (RQ2), E3 (RQ3, H3) |
| Oğulcan Utku Çal | File operations and benchmark | `src/file_ops.c` | E4 (RQ4, H1, H2) |

Shared files: `src/main.c`, `src/builtins.c`, `include/builtins.h`, `Makefile`.

## Build and run

Requirements: Linux (tested on Ubuntu / WSL2), `gcc`, `make`.
The tests and experiment scripts also need `bash` and `python3`.

```bash
make          # builds minishell (-Wall -Wextra -Wpedantic, no warnings)
./minishell   # starts the interactive shell; leave with exit or Ctrl-D
make test     # runs the automated tests
make clean    # removes build output and temporary benchmark files
```

## Supported commands

External commands are run through `PATH` with `execvp` (`ls`, `cat`, `echo` ...).
The following builtin commands are implemented inside the shell:

| Command | Description |
|---|---|
| `myls [-F] [dir]` | Lists a directory in sorted order; with `-F`, appends `/` to directories, `@` to symbolic links and `*` to executables. Default directory is `.` |
| `mydu [-n] [dir]` | Prints the total logical size of regular files in bytes, KiB and MiB; a hard-linked file is counted once. `-n` disables file inode tracking |
| `mylink source target` | Creates a hard link |
| `mysymlink target link_name` | Creates a symbolic link |
| `myreadlink link_name` | Prints the target path stored in a symbolic link |
| `mychmod mode file` | Sets permission bits from an octal mode (e.g. `755`) |
| `myumask [mask]` | Without an argument, prints the current mask; with a mask, sets it and shows the permissions of a file created with 0666 |
| `myunlink file` | Removes a file name from its directory |
| `mycat_bench -m A\|B\|C\|D [-b buffer] source target` | Copies a file with one of four methods (E4): A `read`/`write` 1 byte, B buffered `read`/`write`, C `fgetc`/`fputc`, D buffered `fread`/`fwrite`. Buffer 1–1048576 bytes, default 8192 |
| `exit` | Leaves the shell |

Examples:

```text
minishell$ myls -F doc
minishell$ mydu -n tests
minishell$ mysymlink README.md shortcut
minishell$ myreadlink shortcut
minishell$ mychmod 600 notes.txt
minishell$ myumask 027
minishell$ mycat_bench -m B -b 65536 source.bin target.bin
```

Single and double quotes are supported: `echo "two words" 'one argument'`.

## Redirection

Supported operators: `>`, `>>`, `<`, `N>` (including `2>`), `N>>`, `N>&M` (including `2>&1`).
Redirections are applied in the child process, before the command runs, **from left to right**.

```text
minishell$ ls > list.txt                   # stdout to a file
minishell$ ls >> list.txt                  # stdout appended to a file
minishell$ cat < list.txt                  # stdin from a file
minishell$ ls missing 2> err.txt           # only stderr to a file
minishell$ ls . missing > out.txt 2>&1     # both stdout and stderr to out.txt
minishell$ ls . missing 2>&1 > out.txt     # stdout to out.txt, stderr to the terminal
minishell$ sh -c 'echo hello >&3' 3> fd3.txt
```

The difference between the last two `ls` lines comes from the order: `2>&1`
copies whatever fd 1 points to at that moment. If `> out.txt` is applied first,
both streams go to the file; if `2>&1` is applied first, stderr is bound to the
old fd 1, which still points to the terminal (E1, H4).

## Error handling

Error messages are printed by the program in Turkish; they are shown here exactly as printed.

| Situation | Behaviour |
|---|---|
| Unknown command | `minishell: <command>: command not found`; the child exits with 127 |
| File cannot be executed (permission etc.) | `perror` message; the child exits with 126 |
| Missing file name (`ls >`) | `minishell: sozdizimi hatasi: yonlendirme icin dosya adi eksik` (syntax error: missing file name for redirection) |
| Unclosed quote | `minishell: kapanmamis tirnak` (unclosed quote) |
| Redirection file cannot be opened | Error message with the file path; the command is not run |
| Builtin command errors | Message with the command name and the path (e.g. `myls: dir: Permission denied`); `mydu` skips directories it cannot read, continues, and reports that the total may be incomplete |

An empty line does nothing. No error terminates the shell.

## Tests

```bash
make test
```

`tests/test_suite.sh` runs its own two scenarios and then loads the files under
`tests/cases/` in order; it prints PASS/FAIL for every check and a total at the
end (currently 15 PASS). All 10 minimum test scenarios of the specification are
covered:

| File | Scenarios |
|---|---|
| `tests/test_suite.sh` | 1 external command, 2 `>` and `>>` |
| `tests/cases/10_shell.sh` | 3 `<`, 4 `2>` and `2>&1` (both orders), 5 `N>` |
| `tests/cases/20_dir.sh` | 6 `myls -F`, 7 `mydu` and `mydu -n` (trees with and without hard links) |
| `tests/cases/30_fileops.sh` | 8 links, `mychmod`, `myumask`, 9 unlink with an open fd, 10 `mycat_bench` with all four methods |

The test data is generated by the scripts in a temporary directory (`mktemp -d`)
on every run and removed at the end, which is why `tests/testdata/` and
`tests/expected/` are empty. The tests do not need root privileges.
`tests/unlink_demo.c` is a standalone unlink demo compiled and run by test 9.

## Experiments

Each experiment's script, raw output, table and measurement environment are under
`doc/`. The scripts are run from the project root after `make`; they overwrite
the existing result files.

| Experiment | Topic | Command | Output |
|---|---|---|---|
| E1 | Redirection order (RQ1, H4) | `bash doc/e1/run_e1.sh` | `doc/e1/` |
| E2 | Effect of file count and depth on traversal (RQ2) | `bash doc/e2/run_e2.sh` | `doc/e2/` |
| E3 | Effect of hard-link tracking on the total size (RQ3, H3) | `bash doc/e3/run_e3.sh` | `doc/e3/` |
| E4 | I/O buffering methods (RQ4, H1, H2) | `bash tests/run_bench.sh` | `bench_out/` |

To update the E4 table and charts after a new measurement:

```bash
cp bench_out/results.csv bench_out/summary.csv bench_out/ortam.txt doc/e4/
python3 doc/e4/e4_tablo.py      # produces doc/e4/table.md and two .svg charts
```

`bench_out/` is a temporary measurement directory (about 220 MiB); it is not
added to the repository and is removed by `make clean`.

After a new E2 run, `python3 doc/e2/e2_tablo.py` regenerates `doc/e2/table.md`
and `doc/e2/fig_traversal.svg` from `doc/e2/summary.csv`.

## Report

The final report is `doc/Project_Report.pdf`. It is assembled from the section
files in `doc/report/` (ordered by their `[x.y]` tags) with
`python3 doc/report/tools/build_report.py`, which needs `pandoc` and
Chrome/Chromium.

## Directory layout

```text
Makefile
README.md
include/            header files
src/                main.c, shell.c, redirection.c, builtins.c, dir_manager.c, file_ops.c
tests/
  test_suite.sh     entry point of make test
  cases/            per-module test files
  run_bench.sh      E4 measurement script
  unlink_demo.c     unlink with an open fd demo
doc/
  Project_Report.pdf  final report
  e1/ e2/ e3/ e4/   experiment scripts, results and tables
  report/           report sections (Markdown), tools/ builds the figure and the PDF
```

## Known limitations

Mini-shell and redirection:
- Pipes (`|`), background execution (`&`), `&&`, `||`, `;`, environment variable
  expansion (`$VAR`), wildcards (`*`, `?`) and backslash (`\`) escaping are not
  supported. One command is run per line.
- All builtins except `exit` run in a child process so that redirections do not
  affect the main shell. As a result there is no `cd`, and a change made with
  `myumask` does not persist in the shell.
- Fixed limits: a line can be at most 4095 characters (longer lines are split and
  the rest is read as a separate command), at most 128 arguments, 256 tokens and
  64 redirections per command.

Directory module:
- `myls` also lists the `.` and `..` entries; sorting is by byte order (`strcmp`).
- Symbolic links are not followed; `mydu` adds neither the link itself nor its target to the total.
- `mydu` sums only the logical size (`st_size`) of regular files; it does not
  measure allocated disk blocks.

File operations and benchmark:
- `myreadlink` works only on symbolic links; on a regular file it reports `Invalid argument`.
- `mycat_bench` timings are taken through the shell, so they include the cost of
  starting minishell and creating the process; this is noticeable for very short
  measurements (a few ms).
- The E4 measurements were taken on WSL2 with millisecond resolution.
