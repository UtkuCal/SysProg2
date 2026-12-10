**Table 2.** E2 traversal results (mean of three measured runs after one warm-up).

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
| 1000 (permission case) | 5 | 6 | 0.004214 | 1 | yes |

Depth counts edges from the root; directory counts include the root.
File and directory counts describe the complete fixture inventory.
In the permission case, the deepest directory has mode 000. The reported partial size and the expected permission error both passed validation in all three runs.

Fixtures were stored on tmpfs under /tmp; result files were stored on ext4. Wall time includes minishell startup, fork, the builtin command and shell exit.
