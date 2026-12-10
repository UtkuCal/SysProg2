<!-- Sahibi: Utku. Hedef: ~300 kelime + Table 5. -->

## [6.4] Correctness: automated tests

`make test` generates its test data in a temporary directory (`mktemp -d`),
needs no root privileges and prints PASS or FAIL with the scenario name. The 10
minimum scenarios are covered by 15 checks, all passing (Table 5). Every module
was also run under `valgrind --leak-check=full --track-fds=yes`, including error
paths: no errors, no leaked memory and no open descriptors in any process.

**Table 5.** Automated test checks and their results on the final version.

| # | Check | Result |
|---|---|---|
| 1 | External command (`echo`) runs in a child process and its output appears | PASS |
| 2 | `echo test > out.txt`, then `echo more >> out.txt` | PASS |
| 3 | `cat < input.txt` | PASS |
| 4a | `> out.txt 2>&1`: stdout and stderr both in the file | PASS |
| 4b | `2>&1 > out.txt`: stderr on the terminal, stdout in the file | PASS |
| 4c | `2> err.txt`: only stderr in the file | PASS |
| 5 | `3>` and `9>` with a command writing to that descriptor | PASS |
| 6 | `myls -F` suffixes for file, directory, symlink and executable, sorted | PASS |
| 7 | `mydu` and `mydu -n` against expected totals, trees with and without hard links | PASS |
| 8a | Hard link (same inode, link count), symbolic link and `myreadlink` | PASS |
| 8b | `mychmod` sets the mode and rejects an invalid mode | PASS |
| 8c | `myumask 077` gives 0600, `027` gives 0640 | PASS |
| 9 | Data readable through an open descriptor after `unlink()` | PASS |
| 10a | Four copy methods produce identical output for all buffer sizes | PASS |
| 10b | The benchmark script records results for every case | PASS |

## [8] Conclusion and future work

The project combined process control, descriptor redirection, directory
traversal with metadata, links and buffered I/O in one modular program, and
each mechanism was examined with a measurable question:

- **H4 (supported):** redirections are applied from left to right; `> out.txt 2>&1` and `2>&1 > out.txt` send stderr to different targets, as verified in all 10 E1 scenarios.
- **RQ2:** traversal time grows with the number of files (from about 3 ms for 100 files to about 40 ms for 10000 files); depths 1 to 10 showed no consistent effect, and very small trees are dominated by the start-up cost of the shell.
- **H3 (supported for the tested trees):** without hard-link tracking, `mydu -n` reported 8000 instead of 6000 bytes (+33.3%) on the tree with hard links, and the same value on the tree without hard links.
- **H1 and H2 (supported):** byte-level system calls were about 1,400 times slower than an 8 KiB buffer, and the gain from larger buffers decreased with each step.

The main lessons were that the order of `dup2()` calls defines the result, that
files must be identified by `(st_dev, st_ino)` rather than by name, and that the
cost of I/O is dominated by the number of system calls rather than the amount
of data. Possible extensions beyond the core scope are pipes, background
execution and job control, a `cd` built-in that runs in the parent process, and
repeating E4 on native Linux and with larger files to separate the start-up cost
of the shell from the copy time.
