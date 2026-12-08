# E2 - Directory traversal experiment

## Method
- Independent variables: regular-file count (100, 1000, 10000)
  and maximum directory depth (1, 5, 10).
- Three measured runs per configuration, after one unmeasured warm-up.
- Each regular file contains 256 bytes. No hard links or symbolic links
  are used in these E2 fixtures.
- Files are distributed round-robin across the root and nested directories.
- Depth is the number of edges from the root to the deepest directory.
- Directory counts include the root; file/directory counts are fixture
  inventory counts measured before permissions are restricted.
- Wall time includes minishell startup, command parsing, fork, mydu,
  output collection and shell exit. It is not an isolated mydu timer.
- User and system CPU times include the minishell process and its waited
  child processes. Tree creation and warm-up are outside measured runs.
- Timing uses Python perf_counter; CPU times use RUSAGE_CHILDREN.
- These are warm-cache measurements; caches are not forcibly cleared.
- The same minishell binary and environment are used throughout.
- LC_ALL=C keeps diagnostics and decimal formatting consistent.
- No fsync or physical-disk throughput measurement is performed.

## Permission-error case
An additional 1000-file, depth-5 tree has its deepest directory set
to mode 000. The experiment runs without root privileges.
The inaccessible files remain part of the fixture inventory, but their
sizes are excluded from the expected partial total.
Each measured run must produce exactly one path error containing
"Permission denied", and must still print the correct partial total.
The general partial-total warning is not counted as a second error.

The minishell is explicitly sent exit after mydu. Its process exit status
does not represent the builtin's status; totals and stderr are checked
separately.

## Artifacts
- results.csv: all 30 measured runs.
- summary.csv: per-case means, wall-time range and correctness.
- ortam.txt: environment, source revision and binary hash.
- raw/: stdout, stderr and timings for each measured run.
- run_e2.sh: reproducible fixture generation and measurement.

## Reproduction
From the repository root:

```bash
make
bash doc/e2/run_e2.sh
```

Temporary trees are removed at the end. Existing result artifacts in this
directory are overwritten when the experiment is repeated.
