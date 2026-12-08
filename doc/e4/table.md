E4 - Copy performance (20 MiB source, real time of each run and means of 3 runs; measured with bash time around "printf 'mycat_bench ...' | minishell")

| Method / Buffer | Run 1 (s) | Run 2 (s) | Run 3 (s) | Mean real (s) | Mean user (s) | Mean sys (s) | Output correct |
|---|---:|---:|---:|---:|---:|---:|:---:|
| A: read/write - 1 byte | 35.566 | 34.244 | 34.017 | 34.609 | 2.596 | 31.967 | yes (3/3) |
| B: read/write - 128 B | 0.305 | 0.301 | 0.300 | 0.302 | 0.023 | 0.277 | yes (3/3) |
| B: read/write - 1 KiB | 0.072 | 0.071 | 0.057 | 0.067 | 0.011 | 0.056 | yes (3/3) |
| B: read/write - 8 KiB | 0.036 | 0.021 | 0.019 | 0.025 | 0.001 | 0.023 | yes (3/3) |
| B: read/write - 64 KiB | 0.029 | 0.013 | 0.011 | 0.018 | 0.001 | 0.015 | yes (3/3) |
| C: fgetc/fputc - 1 byte | 0.133 | 0.121 | 0.131 | 0.128 | 0.097 | 0.031 | yes (3/3) |
| D: fread/fwrite - 128 B | 0.048 | 0.034 | 0.033 | 0.038 | 0.009 | 0.029 | yes (3/3) |
| D: fread/fwrite - 1 KiB | 0.031 | 0.037 | 0.029 | 0.032 | 0.004 | 0.028 | yes (3/3) |
| D: fread/fwrite - 8 KiB | 0.026 | 0.042 | 0.026 | 0.031 | 0.005 | 0.026 | yes (3/3) |
| D: fread/fwrite - 64 KiB | 0.031 | 0.021 | 0.018 | 0.023 | 0.002 | 0.019 | yes (3/3) |
