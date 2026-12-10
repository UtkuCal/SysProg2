#!/usr/bin/env bash
set -eu

if ! command -v python3 > /dev/null 2>&1; then
    echo "Hata: python3 gerekli." >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

python3 - "$ROOT" "$SCRIPT_DIR" <<'PY'
import csv
import datetime
import hashlib
import os
import platform
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(sys.argv[1])
OUT = Path(sys.argv[2])
RAW = OUT / "raw"
SHELL = ROOT / "minishell"
REPEATS = 3

os.environ["LC_ALL"] = "C"

if not SHELL.is_file() or not os.access(SHELL, os.X_OK):
    sys.exit("Hata: minishell bulunamadi. Once make calistirin.")

OUT.mkdir(parents=True, exist_ok=True)
RAW.mkdir(parents=True, exist_ok=True)


def command_output(args):
    result = subprocess.run(
        args,
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    return (result.stdout or result.stderr).strip()


def create_tree(tree, hardlinks):
    (tree / "alt" / "ic").mkdir(parents=True)

    (tree / "a.bin").write_bytes(b"a" * 1000)
    (tree / "alt" / "b.bin").write_bytes(b"b" * 2000)
    (tree / "alt" / "ic" / "c.bin").write_bytes(b"c" * 3000)

    extra_paths = [
        tree / "a_ikinci.bin",
        tree / "alt" / "ic" / "a_ucuncu.bin",
    ]

    for path in extra_paths:
        if hardlinks:
            os.link(tree / "a.bin", path)
        else:
            path.write_bytes(b"a" * 1000)

    paths = sorted(tree.rglob("*.bin"))

    if len(paths) != 5:
        raise RuntimeError("Agacta 5 normal dosya ismi bulunmali.")

    keys = {
        (path.stat().st_dev, path.stat().st_ino)
        for path in paths
    }

    expected_unique = 3 if hardlinks else 5

    if len(keys) != expected_unique:
        raise RuntimeError("Beklenen bagimsiz inode sayisi yanlis.")

    if any(
        path.stat().st_nlink != 1
        for path in paths
    ) and not hardlinks:
        raise RuntimeError("Hard link'siz agacta link sayisi 1 olmali.")

    if hardlinks:
        if (tree / "a.bin").stat().st_nlink != 3:
            raise RuntimeError("a.bin icin link sayisi 3 olmali.")

    return paths


def run_mydu(tree, no_tracking):
    option = "-n " if no_tracking else ""
    command = f'mydu {option}"{tree}"\nexit\n'

    result = subprocess.run(
        [str(SHELL)],
        input=command,
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
        timeout=60,
    )

    matches = re.findall(
        r"(\d+) bayt \([0-9.]+ KiB, [0-9.]+ MiB\)",
        result.stdout,
    )

    total = int(matches[0]) if len(matches) == 1 else None
    return result, total


def write_csv(path, fields, rows):
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(
            handle,
            fieldnames=fields,
            lineterminator="\n",
        )
        writer.writeheader()
        writer.writerows(rows)


environment = [
    f"tarih: {datetime.datetime.now().astimezone().isoformat()}",
    f"platform: {platform.platform()}",
    f"python: {platform.python_version()}",
    f"git_commit: {command_output(['git', 'rev-parse', 'HEAD'])}",
    f"git_status:\n{command_output(['git', 'status', '--short'])}",
    f"minishell_sha256: {hashlib.sha256(SHELL.read_bytes()).hexdigest()}",
    f"dir_manager_sha256: {hashlib.sha256((ROOT / 'src/dir_manager.c').read_bytes()).hexdigest()}",
    f"tekrar: {REPEATS}",
    "locale: LC_ALL=C",
]

rows = []
inventory = []
failed = False

# Beklenen degerler mydu ciktisindan degil, agac tasarimindan gelir.
cases = [
    ("with_hardlinks", True, 6000, 8000),
    ("without_hardlinks", False, 8000, 8000),
]

with tempfile.TemporaryDirectory(prefix="sysprog2_e3_") as temporary:
    base = Path(temporary)

    environment.append(
        "test_agaci_dosya_sistemi:\n"
        + command_output(["df", "-T", str(base)])
    )

    (OUT / "ortam.txt").write_text(
        "\n".join(environment) + "\n",
        encoding="utf-8",
    )

    for case, hardlinks, expected_unique, expected_names in cases:
        tree = base / case
        paths = create_tree(tree, hardlinks)

        for path in paths:
            info = path.stat()
            inventory.append({
                "tree": case,
                "path": str(path.relative_to(tree)),
                "device": info.st_dev,
                "inode": info.st_ino,
                "nlink": info.st_nlink,
                "size_bytes": info.st_size,
            })

        for no_tracking in (False, True):
            mode = "mydu_n" if no_tracking else "mydu"
            expected = (
                expected_names if no_tracking else expected_unique
            )

            for repeat in range(1, REPEATS + 1):
                result, total = run_mydu(tree, no_tracking)

                correct = (
                    result.returncode == 0
                    and total == expected
                    and not result.stderr.strip()
                )
                failed = failed or not correct

                raw_text = (
                    f"tree: {case}\n"
                    f"mode: {mode}\n"
                    f"repeat: {repeat}\n"
                    f"expected_bytes: {expected}\n"
                    f"observed_bytes: {total}\n"
                    f"minishell_returncode: {result.returncode}\n"
                    "\n--- stdout ---\n"
                    + result.stdout
                    + "\n--- stderr ---\n"
                    + result.stderr
                )

                (RAW / f"{case}_{mode}_r{repeat}.txt").write_text(
                    raw_text,
                    encoding="utf-8",
                )

                rows.append({
                    "tree": case,
                    "mode": mode,
                    "repeat": repeat,
                    "observed_bytes": total,
                    "expected_bytes": expected,
                    "correct": "yes" if correct else "no",
                })

                print(
                    f"{case}, {mode}, tekrar {repeat}/{REPEATS}: "
                    f"sonuc={total}, beklenen={expected}, "
                    f"dogru={'evet' if correct else 'HAYIR'}",
                    flush=True,
                )

write_csv(
    OUT / "results.csv",
    [
        "tree", "mode", "repeat",
        "observed_bytes", "expected_bytes", "correct",
    ],
    rows,
)

write_csv(
    OUT / "inventory.csv",
    ["tree", "path", "device", "inode", "nlink", "size_bytes"],
    inventory,
)

table = [
    "**Table 3.** E3 total size with and without hard-link tracking.",
    "",
    "| Tree | mydu (bytes) | mydu -n (bytes) | Expected unique bytes | Expected per-name bytes | Deviation of mydu -n | Checks |",
    "|---|---:|---:|---:|---:|---|---|",
]

for case, _, expected_unique, expected_names in cases:
    normal = [
        row for row in rows
        if row["tree"] == case and row["mode"] == "mydu"
    ]
    untracked = [
        row for row in rows
        if row["tree"] == case and row["mode"] == "mydu_n"
    ]
    group = normal + untracked

    # Farkli tekrar sonuclari varsa tabloda gizleme.
    normal_values = ", ".join(sorted({
        str(row["observed_bytes"]) for row in normal
    }))
    untracked_values = ", ".join(sorted({
        str(row["observed_bytes"]) for row in untracked
    }))

    # Sapmayi beklenen degilden, gercek olcumden hesapla.
    deviations = set()
    for row in untracked:
        observed = row["observed_bytes"]
        if observed is None:
            deviations.add("unavailable")
            continue

        difference = observed - expected_unique
        if difference == 0:
            deviations.add("0 bytes (0%)")
        elif expected_unique == 0:
            deviations.add(f"{difference:+d} bytes (N/A)")
        else:
            percentage = 100.0 * difference / expected_unique
            deviations.add(
                f"{difference:+d} bytes ({percentage:+.1f}%)"
            )

    deviation_text = ", ".join(sorted(deviations))
    passed = sum(row["correct"] == "yes" for row in group)
    label = (
        "With hard links"
        if case == "with_hardlinks"
        else "Without hard links"
    )

    table.append(
        f"| {label} | {normal_values} | {untracked_values} | "
        f"{expected_unique} | {expected_names} | "
        f"{deviation_text} | {passed}/{len(group)} |"
    )

(OUT / "table.md").write_text(
    "\n".join(table) + "\n",
    encoding="utf-8",
)

readme = """# E3 - Hard-link tracking experiment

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
"""

(OUT / "README.md").write_text(readme, encoding="utf-8")

print(f"\nSonuclar: {OUT}")
print(f"Toplam: {len(rows)} kontrol")

if failed:
    sys.exit("HATA: En az bir E3 kontrolu basarisiz.")

print("Tum E3 kontrolleri gecti.")
PY
