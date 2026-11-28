# SysProg2 — Mini-Shell ve Dosya Sistemi Analiz Aracı

SWE-301 Sistem Programlama, Proje 2 (2026–2027 Güz) — Sakarya Üniversitesi

C (POSIX) ile yazılmış, yönlendirme destekli mini-shell ve dosya sistemi analiz araçları.

## Ekip ve modüller

| Üye | Modül | Dosyalar | Deney |
|---|---|---|---|
| Ahmet | Mini-shell ve yönlendirme | `src/shell.c`, `src/redirection.c` | RQ1, H4 (E1) |
| Burak | Dizin ve inode analizi | `src/dir_manager.c` | RQ2, RQ3 (E2, E3) |
| Utku | Dosya işlemleri ve benchmark | `src/file_ops.c` | RQ4, H1, H2 (E4) |

## Derleme ve çalıştırma

```bash
make          # minishell üretir
./minishell
make test     # otomatik testler
make clean
```

## Komutlar

| Komut | Açıklama |
|---|---|
| `myls -F [dizin]` | Sıralı listeleme; `/` dizin, `@` symlink, `*` çalıştırılabilir |
| `mydu [-n] [dizin]` | Toplam mantıksal boyut; `-n` hard link takibini kapatır |
| `mylink`, `mysymlink`, `myreadlink` | Link işlemleri |
| `mychmod`, `myumask`, `myunlink` | İzin ve silme işlemleri |
| `mycat_bench -m A|B|C|D [-b N] kaynak hedef` | Kopyalama benchmark'ı |

Yönlendirmeler: `>`, `>>`, `<`, `2>`, `2>&1`, `N>` (soldan sağa uygulanır)

## Bilinen sınırlamalar

TODO
