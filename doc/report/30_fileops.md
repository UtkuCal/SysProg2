<!-- Sahibi: Utku. Hedef: ~600 kelime + Table 4, Figure 3, Figure 4. -->

## [4.3] Design decisions: file and link operations, benchmark

Each of the six commands wraps one system call and reports errors with the
command name and path. `myreadlink` reserves one byte for the NUL that
`readlink()` does not write; `mychmod` accepts only a complete octal mode up to
`07777`. Since built-ins run in a child, `myumask` shows its effect within the
same call: it sets the mask, creates a file with mode `0666`, prints the
resulting mode (`0666 & ~mask`) and removes the file. `tests/unlink_demo.c`
shows that after `unlink()` the name is gone (`stat()` fails with `ENOENT`,
`fstat()` reports `st_nlink = 0`) while the data is still readable through the
open descriptor until the final `close()`.

In `mycat_bench`, method B writes through a `write_all` loop so a short write
never loses data; C keeps the result of `fgetc()` in an `int` so that a `0xFF`
byte is not taken for `EOF`; C and D check `fflush()` and `ferror()` before
`fclose()`. A copy onto the source itself is refused by comparing
`(st_dev, st_ino)` before the target is truncated. On every path, including
errors, buffers are freed and descriptors and streams are closed; valgrind
reported no leaks and no open descriptors (Section 6.4).

## [5.3] Experimental method: E4 (RQ4, H1, H2)

- **Independent variables:** method (A-D) and buffer size for B and D (128 B, 1 KiB, 8 KiB, 64 KiB).
- **Measured:** real, user and system time; copy correctness, checked with `cmp` (size and content) after every run.
- **Test data and constants:** one 20 MiB (20,971,520 bytes) random file, read once beforehand so it is in the page cache; same machine, file system and binary for all runs; each case writes its own target (`dst_<method>_<buffer>.bin`), deleted and recreated before every run.
- **Measurement:** `tests/run_bench.sh` runs each case 3 times as `printf 'mycat_bench ...\nexit\n' | minishell` under bash `time` (1 ms resolution). The time covers starting minishell, the `fork()` and the copy; for C and D it includes flushing the stdio buffer with `fflush()`/`fclose()`. Data goes to the page cache; there is no `fsync()`, so disk write-back is not measured.
- **Environment:** Ubuntu 26.04.1 LTS on WSL2 (kernel 6.18.58.1), ext4, AMD Ryzen AI 7 350 (16 logical cores), 15 GiB RAM.

## [6.3] Results: E4

All 30 copies were identical to the source (Table 4, Figures 3 and 4).

**Table 4.** E4 copy performance: real time of each run and means of 3 runs (seconds).

| Method / Buffer | Run 1 | Run 2 | Run 3 | Mean real | Mean user | Mean sys | Correct |
|---|---:|---:|---:|---:|---:|---:|:---:|
| A: read/write - 1 byte | 35.566 | 34.244 | 34.017 | 34.609 | 2.596 | 31.967 | 3/3 |
| B: read/write - 128 B | 0.305 | 0.301 | 0.300 | 0.302 | 0.023 | 0.277 | 3/3 |
| B: read/write - 1 KiB | 0.072 | 0.071 | 0.057 | 0.067 | 0.011 | 0.056 | 3/3 |
| B: read/write - 8 KiB | 0.036 | 0.021 | 0.019 | 0.025 | 0.001 | 0.023 | 3/3 |
| B: read/write - 64 KiB | 0.029 | 0.013 | 0.011 | 0.018 | 0.001 | 0.015 | 3/3 |
| C: fgetc/fputc - 1 byte | 0.133 | 0.121 | 0.131 | 0.128 | 0.097 | 0.031 | 3/3 |
| D: fread/fwrite - 128 B | 0.048 | 0.034 | 0.033 | 0.038 | 0.009 | 0.029 | 3/3 |
| D: fread/fwrite - 1 KiB | 0.031 | 0.037 | 0.029 | 0.032 | 0.004 | 0.028 | 3/3 |
| D: fread/fwrite - 8 KiB | 0.026 | 0.042 | 0.026 | 0.031 | 0.005 | 0.026 | 3/3 |
| D: fread/fwrite - 64 KiB | 0.031 | 0.021 | 0.018 | 0.023 | 0.002 | 0.019 | 3/3 |

![Figure 3](../e4/fig_all_methods.svg)

**Figure 3.** Mean real time (s, log scale) for each method; the line marks the shortest and longest of the 3 runs.

![Figure 4](../e4/fig_buffer_size.svg)

**Figure 4.** Mean real time (s) against buffer size for methods B and D.

## [7.3] Discussion: H1 and H2

**H1 is supported.** A took 34.609 s, 115 times longer than B with 128 B and
1,384 times longer than B with 8 KiB (Figure 3); 92% of it was system time. A makes about
41.9 million system calls (about 0.83 µs each) and B with 128 B about 0.33
million (about 0.92 µs each): the cost is set by the number of calls, not by the
amount of data.

**H2 is supported.** Each step multiplies the buffer by 8, but B gains 4.51
times from 128 B to 1 KiB, 2.68 times to 8 KiB and only 1.39 times to 64 KiB
(Figure 4). With about 640 calls left at 64 KiB, the remaining 10-20 ms are
memory copies, page-cache writes and the start-up of minishell, which every
measurement includes.

**stdio.** C is 270 times faster than A because stdio buffers the stream, but it
is 5 times slower than B with 8 KiB and mostly user time (76%): one locked
library call per byte. D with 128 B is 8 times faster than B with 128 B and stays
between 0.023 and 0.038 s for all sizes, because the stdio stream buffer, not
the size passed to `fread()`/`fwrite()`, sets the number of system calls.

**Variation and limitations.** Runs of A differ by 4.5%. In four short cases the
first run is 10-18 ms slower, and D 8 KiB has one slow run; at a 1 ms timer
resolution, CPU frequency changes and background activity in Windows/WSL2 are
significant, so the conclusions rely on means and order-of-magnitude
differences. An earlier run on another day (before the targets were separated)
gave 36.98 s for A; absolute values vary, the ratios do not. The results apply to
this WSL2/ext4 system with a warm page cache.
