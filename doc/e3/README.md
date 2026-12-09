# E3 - Hard-link tracking experiment

## Research question
RQ3: How does inode tracking affect the calculated total when
multiple directory entries refer to the same regular file?

## Method
- Independent variables: file-inode tracking enabled (`mydu`) or
  disabled (`mydu -n`), and hard links present or absent.
- Measured value: calculated logical size in bytes.
- Both trees contain the same five regular-file names in three directories.
- The two additional names refer to the original 1000-byte file in the
  hard-link tree; they are independent 1000-byte files in the other tree.
- Three runs are made for each tree/mode combination: 12 checks in total.
- Conditions held constant: minishell binary, directory layout, file names,
  per-name sizes, machine, locale and absence of symbolic links.
- Directory-inode tracking remains enabled in both modes.
- This is a correctness comparison, not a timing experiment.

## Manual expected values
The base files contain 1000, 2000 and 3000 bytes.

With hard links:
- Unique-file total: 1000 + 2000 + 3000 = 6000 bytes.
- Per-name total: 1000 * 3 + 2000 + 3000 = 8000 bytes.

Without hard links:
- Five independent files: 1000 * 3 + 2000 + 3000 = 8000 bytes.
- Both modes must report 8000 bytes.

The expected values are fixed from this construction, independently of
the output of mydu. inventory.csv records device, inode, link count and
size for each file name before the temporary trees are removed.

## Interpretation
If all checks pass, inode tracking prevents duplicate counting in the
hard-link tree, while leaving the result unchanged without hard links.
The experiment tests logical file size, not allocated disk blocks.

## Artifacts
- results.csv: all 12 checks.
- inventory.csv: file identities and sizes.
- table.md: Table 3 for the report.
- ortam.txt: environment, source revision and binary/source hashes.
- raw/: captured stdout and stderr.
- run_e3.sh: fixture generation and reproduction script.

## Reproduction
From the repository root:

```bash
make
bash doc/e3/run_e3.sh
```

The script uses temporary trees and removes them at the end.
Existing E3 result artifacts are overwritten when repeated.
The minishell receives exit after the command; its exit code does not
represent the builtin's exit status. Output and stderr are checked too.
