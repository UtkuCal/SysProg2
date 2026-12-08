E1 - Effect of redirection operators and order on stdout and stderr targets (`LC_ALL=C`, same `minishell` binary and temporary directory per case)

| Case | Command | stdout target | stderr target | File contents | Verified |
|---|---|---|---|---|:---:|
| S01 | `ls var_dosya yok_dosya` | terminal (fd 1) | terminal (fd 2) | — | yes |
| S02 | `ls var_dosya yok_dosya > out.txt` | out.txt | terminal (fd 2) | var_dosya | yes |
| S03 | `ls var_dosya yok_dosya 2> err.txt` | terminal (fd 1) | err.txt | ls: cannot access 'yok_dosya': No such file or directory | yes |
| S04 | `ls var_dosya yok_dosya > out.txt 2>&1` | out.txt | out.txt | ls: cannot access 'yok_dosya': No such file or directory \| var_dosya | yes |
| S05 | `ls var_dosya yok_dosya 2>&1 > out.txt` | out.txt | terminal (original fd 1) | var_dosya | yes |
| S06 | `ls var_dosya yok_dosya >> out.txt 2>&1` | out.txt (append) | out.txt (append) | header \| ls: cannot access 'yok_dosya': No such file or directory \| var_dosya | yes |
| S07 | `echo merhaba > a.txt > b.txt` | b.txt (a.txt empty) | terminal (fd 2) | a.txt: (empty); b.txt: merhaba | yes |
| S08 | `sh -c 'echo merhaba >&3' 3> out3.txt` | terminal (fd 1); fd 3 -> out3.txt | terminal (fd 2) | merhaba | yes |
| S09 | `sh -c 'echo dokuz >&9' 9> out9.txt` | terminal (fd 1); fd 9 -> out9.txt | terminal (fd 2) | dokuz | yes |
| S10 | `cat < input.txt > out.txt` | out.txt (stdin <- input.txt) | terminal (fd 2) | satir1 \| satir2 | yes |
