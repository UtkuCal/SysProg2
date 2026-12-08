<!-- Sahibi: Utku. Kapak sayfa kazanmak icin tam sayfa degil, 1. sayfanin ust kismi. -->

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

<!-- Projenin cozdugu sistem programlama problemleri; amac; arastirma sorulari RQ1-RQ4 tek tabloda. -->

## [2] Technical background

<!-- Sadece projede gercekten kullanilan kavramlar: process (fork/execvp/waitpid),
file descriptor ve dup2, stat/lstat ve inode (st_dev, st_ino), hard/symbolic link,
umask, unlink ve acik fd, kullanici alani ve cekirdek arasindaki I/O tamponlama. -->

## [3] System architecture

<!-- Moduller (shell.c, redirection.c, builtins.c, dir_manager.c, file_ops.c),
veri akisi: satir okuma -> tokenize -> yonlendirme ayirma -> fork -> child'da
yonlendirme + builtin ya da execvp -> parent waitpid.
Figure 1: architecture diagram. Gorev dagilimi tablosu. -->

**Figure 1.** TODO
