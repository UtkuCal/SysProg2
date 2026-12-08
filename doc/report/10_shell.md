<!-- Sahibi: Ahmet. Hedef: ~600 kelime + Table 1. -->

## [4.1] Design decisions: mini-shell and redirection

<!-- Process modeli: fork -> child -> execvp, parent waitpid.
Builtin komutlar neden child'da calisiyor (sonucu: myumask kalici degil).
Tokenizer: bosluk, tek/cift tirnak; yonlendirme token'larinin ayrilmasi; sozdizimi hatalari.
Yonlendirmeler child'da, execvp'den once, soldan saga; dup2 sonrasi gecici fd close.
Hata durumlari: komut yok (127), izin yok (126), dosya acilamadi; perror. -->

## [5.1] Experimental method: E1 (RQ1, H4)

<!-- Bagimsiz degisken: yonlendirme operatorlerinin sirasi.
Olculen: stdout hedefi, stderr hedefi, dosya icerigi.
Sabit kosullar: ayni komut (ornek: ls var_dosya yok_dosya), ayni dizin, ayni minishell.
Senaryolar: "> out.txt 2>&1" ve "2>&1 > out.txt" mutlaka; ek olarak "2> err.txt", "3>". -->

## [6.1] Results: E1

**Table 1.** Effect of redirection order on stdout and stderr targets.

| Command | stdout target | stderr target | Contents of out.txt |
|---|---|---|---|
| TODO | | | |

<!-- Tabloyu metinde yorumlayin. -->

## [7.1] Discussion: H4

<!-- H4: supported / partially supported / rejected?
Teknik neden: dup2(1, 2) o anki fd 1'in hedefini kopyalar; sira bu yuzden onemli.
Sinirlamalar. -->
