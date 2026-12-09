**Table 3.** E3 total size with and without hard-link tracking.

| Tree | mydu (bytes) | mydu -n (bytes) | Expected unique bytes | Expected per-name bytes | Deviation of mydu -n | Checks |
|---|---:|---:|---:|---:|---|---|
| With hard links | 6000 | 8000 | 6000 | 8000 | +2000 bytes (+33.3%) | 6/6 |
| Without hard links | 8000 | 8000 | 8000 | 8000 | 0 bytes (0%) | 6/6 |
