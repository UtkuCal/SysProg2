<!-- Sahibi: Utku. Kapak PDF'te ayri sayfa olarak basilir (tools/build_report.py). -->

# Custom Mini-Shell and File System Analysis Tool

Sakarya University, Department of Software Engineering
SWE-301 System Programming, 2026-2027 Fall, Term Project 2
Instructor: Prof. Dr. Ünal Çavuşoğlu
GitHub repository: https://github.com/UtkuCal/SysProg2
December 2026

| Student | Student ID | Module |
|---|---|---|
| Ahmet Öztürk | B231202066 | Student 1 - Mini-shell and redirection |
| Muhammet Burak Özyurt | B231202062 | Student 2 - Directory and inode analysis |
| Oğulcan Utku Çal | B231202374 | Student 3 - File operations and benchmark |

## [1] Problem definition and objective

A shell and file system utilities depend on several kernel mechanisms working
together: creating and waiting for processes, rewiring file descriptors before a
program starts, reading directory entries and metadata, distinguishing links
from the files they name, and moving data between user space and the kernel
efficiently. Errors in these show up as wrong output targets, double-counted
sizes, leaked descriptors or slow I/O.

The objective is to implement these mechanisms in one modular C program on
Linux, a mini-shell (`minishell`) with redirection and built-in file system
tools, and to examine their behaviour with measurable questions. Each member
owns one module and at least one research question; the questions and hypotheses
are given in Section 5.

## [2] Technical background

**Processes.** `fork()` duplicates the process; the child replaces its image with
`execvp()`, which searches `PATH`, and the parent collects its exit status with
`waitpid()`. State changed in the child (descriptors, umask) disappears with it.

**Descriptors and `dup2()`.** `dup2(old, new)` makes `new` refer to what `old`
refers to at the moment of the call, after which `old` can be closed; the order
of several `dup2()` calls therefore decides the final targets.

**Metadata and links.** `stat()` follows symbolic links, `lstat()` describes the
link itself. A file is identified by `(st_dev, st_ino)`; `st_nlink` counts its
names and `st_size` is its logical size, which can differ from the allocated
disk blocks. A hard link (`link()`) is another name for the same inode; a
symbolic link (`symlink()`) is a file storing a path, read with `readlink()`.

**Permissions and unlink.** `umask()` clears bits from the mode requested at
creation (`mode & ~mask`); `chmod()` sets them directly. `unlink()` removes a
name; the data is released only when the link count is zero and the last open
descriptor is closed.

**Buffering.** Every `read()`/`write()` is a system call with a fixed
user-kernel transition cost; stdio keeps a user-space buffer per stream and
calls the kernel only when it is empty or full.

## [3] System architecture

The program consists of five functional modules, each with its own header, plus `main.c` as the entry point (Figure 1):

- `main.c` (shared) starts the interactive loop.
- `shell.c` (Student 1) reads a line, splits it into tokens with single and double quote support, separates redirection tokens from `argv`, looks up built-ins before `fork()`, forks, and waits for the child.
- `redirection.c` (Student 1) applies the redirections in the child, from left to right, with `open()`, `dup2()` and `close()`.
- `builtins.c` (shared) maps a command name to a built-in function in the parent; the function itself is called in the child. Every built-in has the signature `int f(int argc, char **argv)`.
- `dir_manager.c` (Student 2) implements `myls -F` and `mydu [-n]`; `file_ops.c` (Student 3) implements the link, permission, umask and unlink commands and `mycat_bench`.

![Figure 1](fig_architecture.svg)

**Figure 1.** Architecture and data flow of minishell. The built-in lookup happens
in the parent before `fork()`; redirections and the built-in or external command
run in the child, so the shell's own descriptors are never modified. Only `exit`
is handled in the parent (consequences in Section 4.1).

**Task allocation.** Each member designed, implemented and tested their own
module, ran its experiment and wrote its report sections: Student 1 (shell,
redirection, E1), Student 2 (directory and inode analysis, E2, E3), Student 3
(file operations, benchmark, E4). Integration, the Makefile, the README, the
automated test suite (`make test`), cross-review of every change through pull
requests, and editing of this report were joint work.

## [5] Experimental method

Four research questions were investigated in the experiments E1-E4. The
hypotheses were not assumed to be true at the outset; each is judged as
supported, partially supported or rejected in Section 7.

- **RQ1 (Student 1):** How does the order of redirection operators affect the targets of stdout and stderr? **H4:** `command > file 2>&1` and `command 2>&1 > file` send the output to different targets, because redirections are applied from left to right.
- **RQ2 (Student 2):** How does directory traversal change as the number of files and the tree depth increase?
- **RQ3 (Student 2):** What deviation arises in the computed total size when hard links are not tracked? **H3:** without hard-link tracking, the total may be inflated by counting a file once per directory entry.
- **RQ4 (Student 3):** What performance difference exists between system-call-based and standard-library-based copying? **H1:** copying one byte per `read()`/`write()` takes longer than buffered system calls. **H2:** a larger `read()`/`write()` buffer first improves performance, but the improvement does not continue at the same rate.

For each experiment, the subsections below state the independent variables, the
measured values, the test data, the measurement method and the conditions held
constant.
