## [4.2] Design decisions: directory listing and inode tracking

`myls` opens a directory with `opendir` and reads entries with `readdir`. Each name is copied using `strdup`, because subsequent calls may overwrite the directory-entry storage. Names are sorted with `qsort` and `strcmp`, then printed and freed. With `-F`, `lstat` identifies the entry itself rather than following symbolic links: directories receive `/`, symbolic links `@`, and executable regular files `*`.

`mydu` uses a dynamically growing queue instead of recursion. Subdirectory paths are queued, and the current directory is closed before the next is opened, keeping at most one `DIR*` open. Entries `.` and `..` are skipped. Symbolic links are neither followed nor counted.

Identity is represented by `(st_dev, st_ino)`. Separate lists prevent duplicate file counting and repeated directory visits. Only regular files with `st_nlink > 1` require file tracking. The `-n` option disables file tracking while retaining directory tracking. The total sums regular-file `st_size` values: logical bytes, not allocated disk blocks. Recoverable path errors are reported with the command name; traversal continues and warns that the total may be incomplete.

## [5.2] Experimental method: E2 (RQ2) and E3 (RQ3, H3)

Both experiments ran on x86-64 WSL2, Linux kernel 6.6.87.2, using an AMD Ryzen 7 8845HS with 16 logical CPUs. WSL exposed approximately 7.4 GiB of memory. Temporary trees were on **tmpfs**, while repository results were stored on ext4.

E2 varied regular-file count (100, 1000, 10000) and maximum depth (1, 5, 10). Each file contained 256 bytes; files were distributed across a nested directory chain. Depth counts edges from the root, and directory counts include the root. File size, generation procedure and executable were held constant. Each configuration received one unmeasured warm-up followed by three measured runs.

Python `perf_counter` measured wall time; `RUSAGE_CHILDREN` recorded user/system CPU time. Timing includes minishell startup, parsing, fork, traversal and exit, but excludes tree creation. Inventory counts were checked independently before measurement. Calculated totals and stderr were validated against expected values. An additional 1000-file, depth-5 case made the deepest directory inaccessible using mode 000, without root privileges.

E3 varied file-inode tracking and hard-link presence. Both trees contained five file names in three directories. Base files held 1000, 2000 and 3000 bytes; two additional names were either hard links to the 1000-byte file or independent copies. Each tree/mode combination ran three times. Expected totals were calculated manually and checked against captured output; inode inventories verified the fixtures.

## [6.2] Results: E2 and E3

**Table 2.** E2 traversal results, mean of three measured runs.

| Files | Depth | Directories | Mean real (s) | Errors per run | Correct |
|---:|---:|---:|---:|---:|:---:|
| 100 | 1 | 2 | 0.003110 | 0 | yes |
| 100 | 5 | 6 | 0.002585 | 0 | yes |
| 100 | 10 | 11 | 0.002972 | 0 | yes |
| 1000 | 1 | 2 | 0.005827 | 0 | yes |
| 1000 | 5 | 6 | 0.005807 | 0 | yes |
| 1000 | 10 | 11 | 0.006535 | 0 | yes |
| 10000 | 1 | 2 | 0.041071 | 0 | yes |
| 10000 | 5 | 6 | 0.040178 | 0 | yes |
| 10000 | 10 | 11 | 0.038713 | 0 | yes |
| 1000, permission case | 5 | 6 | 0.004214 | 1 | yes |

Inventory counts include inaccessible files. The permission case passed by producing the expected error and correct partial total.

![E2 traversal wall time by file count and directory depth](../e2/fig_traversal.svg)

**Figure 2.** E2 wall time versus file count, with one series per depth. Markers show means; bars show minimum–maximum values across three runs. The file-count axis is logarithmic. The permission case is excluded.

Table 2 and Figure 2 show increasing time with file count. At depth 1, the mean rose from 0.003110 to 0.041071 s. All 30 E2 validations passed.

**Table 3.** E3 totals and deviation from the expected unique-file total.

| Tree | mydu (bytes) | mydu -n (bytes) | Expected unique bytes | Deviation of mydu -n |
|---|---:|---:|---:|---|
| With hard links | 6000 | 8000 | 6000 | +2000 bytes (+33.3%) |
| Without hard links | 8000 | 8000 | 8000 | 0 bytes (0%) |

Table 3 shows that disabling tracking overcounts only the hard-link tree. All 12 E3 checks passed.

## [7.2] Discussion: RQ2 and H3

For RQ2, file count increased traversal cost, consistent with additional entry processing and metadata calls. Depths 1–10 showed no consistent monotonic slowdown. For 10000 files, means ranged from 0.038713 to 0.041071 s, with overlapping run ranges. This does not establish that depth has no effect generally.

Small-tree timings include fixed shell/process overhead. Short CPU-time measurements, scheduling variation, warm caches and tmpfs limit broader performance conclusions. The permission case performs less work because one subtree cannot be read; its shorter time is not an optimization.

**H3 is supported for the tested fixtures:** inode tracking removed the +2000-byte (+33.3%) deviation while preserving the correct result without hard links. Limitations include linear searches in inode lists, exclusion of symbolic-link targets, and lack of a consistent snapshot when files change during traversal.
