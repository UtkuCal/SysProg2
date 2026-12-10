#!/usr/bin/env bash
# Burak - E2: dosya sayisi ve dizin derinligi deneyi.
# Kullanim: bash doc/e2/run_e2.sh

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
import resource
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(sys.argv[1])
OUT = Path(sys.argv[2])
SHELL = ROOT / "minishell"
RAW = OUT / "raw"

REPEATS = 3
FILE_SIZE = 256
FILE_COUNTS = (100, 1000, 10000)
DEPTHS = (1, 5, 10)

# Hata mesajlari ve ondalik ayirici sabit olsun.
os.environ["LC_ALL"] = "C"

if os.geteuid() == 0:
    sys.exit("Hata: izin hatasi deneyi root olmadan calistirilmali.")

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


def create_tree(root, file_count, depth):
    """Derinlik: kokten en derin dizine kadar olan kenar sayisi."""
    root.mkdir()
    directories = [root]

    for level in range(1, depth + 1):
        directory = directories[-1] / f"d{level}"
        directory.mkdir()
        directories.append(directory)

    payload = b"x" * FILE_SIZE
    sizes = {directory: 0 for directory in directories}

    for index in range(file_count):
        directory = directories[index % len(directories)]
        path = directory / f"f{index:05d}.bin"
        path.write_bytes(payload)
        sizes[directory] += FILE_SIZE

    # Envanter sayimi izinler kapatilmadan once yapilir.
    actual_files = 0
    actual_directories = 0

    for _, _, filenames in os.walk(root):
        actual_directories += 1
        actual_files += len(filenames)

    if actual_files != file_count:
        raise RuntimeError("Test agacinin dosya sayisi hatali.")

    if actual_directories != depth + 1:
        raise RuntimeError("Test agacinin dizin sayisi hatali.")

    return directories, sizes


def measure(tree):
    command = f'mydu "{tree}"\nexit\n'

    before = resource.getrusage(resource.RUSAGE_CHILDREN)
    start = time.perf_counter()

    process = subprocess.run(
        [str(SHELL)],
        input=command,
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
        timeout=120,
    )

    elapsed = time.perf_counter() - start
    after = resource.getrusage(resource.RUSAGE_CHILDREN)

    totals = re.findall(
        r"(\d+) bayt \([0-9.]+ KiB, [0-9.]+ MiB\)",
        process.stdout,
    )
    total_bytes = int(totals[0]) if len(totals) == 1 else None

    # Genel uyari, ayni hata icin ikinci kez sayilmaz.
    partial_warning = "mydu: hatalar nedeniyle toplam eksik olabilir"
    error_lines = [
        line
        for line in process.stderr.splitlines()
        if line.strip() and line.strip() != partial_warning
    ]

    return {
        "real_s": elapsed,
        "user_s": after.ru_utime - before.ru_utime,
        "sys_s": after.ru_stime - before.ru_stime,
        "total_bytes": total_bytes,
        "error_count": len(error_lines),
        "returncode": process.returncode,
        "stdout": process.stdout,
        "stderr": process.stderr,
    }


def save_raw(case, repeat, result):
    text = (
        f"case: {case}\n"
        f"repeat: {repeat}\n"
        f"minishell_returncode: {result['returncode']}\n"
        f"real_s: {result['real_s']:.6f}\n"
        f"user_s: {result['user_s']:.6f}\n"
        f"sys_s: {result['sys_s']:.6f}\n"
        "\n--- stdout ---\n"
        + result["stdout"]
        + "\n--- stderr ---\n"
        + result["stderr"]
    )

    (RAW / f"{case}_r{repeat}.txt").write_text(
        text, encoding="utf-8"
    )


environment = [
    f"tarih: {datetime.datetime.now().astimezone().isoformat()}",
    f"platform: {platform.platform()}",
    f"cekirdek: {platform.release()}",
    f"python: {platform.python_version()}",
    f"uid: {os.geteuid()}",
    f"git_commit: {command_output(['git', 'rev-parse', 'HEAD'])}",
    f"git_status:\n{command_output(['git', 'status', '--short'])}",
    f"minishell_sha256: {hashlib.sha256(SHELL.read_bytes()).hexdigest()}",
    f"cikti_dosya_sistemi:\n{command_output(['df', '-T', str(OUT)])}",
    f"cpu:\n{command_output(['lscpu'])}",
    f"bellek:\n{command_output(['free', '-h'])}",
    f"tekrar: {REPEATS}",
    f"her_dosyanin_boyutu: {FILE_SIZE} bayt",
    "locale: LC_ALL=C",
]

cases = [
    (f"n{count}_d{depth}", count, depth, False)
    for count in FILE_COUNTS
    for depth in DEPTHS
]
cases.append(("n1000_d5_permission", 1000, 5, True))

rows = []
failed = False

with tempfile.TemporaryDirectory(prefix="sysprog2_e2_") as temporary:
    base = Path(temporary)

    environment.append(
        "test_agaci_dosya_sistemi:\n"
        + command_output(["df", "-T", str(base)])
    )

    (OUT / "ortam.txt").write_text(
        "\n".join(environment) + "\n", encoding="utf-8"
    )

    for case, count, depth, permission_case in cases:
        tree = base / case
        directories, sizes = create_tree(tree, count, depth)

        expected_bytes = count * FILE_SIZE
        blocked = directories[-1] if permission_case else None

        try:
            if blocked is not None:
                expected_bytes -= sizes[blocked]
                blocked.chmod(0)

                if os.access(blocked, os.R_OK | os.X_OK):
                    raise RuntimeError(
                        "Izin hatasi olusturulamadi; deney durduruldu."
                    )

            # Isinma taramasi olcumlere dahil edilmez.
            measure(tree)

            for repeat in range(1, REPEATS + 1):
                result = measure(tree)
                save_raw(case, repeat, result)

                expected_errors = 1 if permission_case else 0
                correct = (
                    result["returncode"] == 0
                    and result["total_bytes"] == expected_bytes
                    and result["error_count"] == expected_errors
                )

                if permission_case:
                    correct = (
                        correct
                        and "Permission denied" in result["stderr"]
                    )

                failed = failed or not correct

                rows.append({
                    "case": case,
                    "files": count,
                    "directories": len(directories),
                    "depth": depth,
                    "permission_case": "yes" if permission_case else "no",
                    "repeat": repeat,
                    "real_s": result["real_s"],
                    "user_s": result["user_s"],
                    "sys_s": result["sys_s"],
                    "total_bytes": result["total_bytes"],
                    "expected_bytes": expected_bytes,
                    "error_count": result["error_count"],
                    "correct": "yes" if correct else "no",
                })

                print(
                    f"{case} tekrar {repeat}/{REPEATS}: "
                    f"{result['real_s']:.6f} s, "
                    f"dosya={count}, dizin={len(directories)}, "
                    f"hata={result['error_count']}, "
                    f"dogru={'evet' if correct else 'HAYIR'}",
                    flush=True,
                )
        finally:
            # Gecici agacin temizlenebilmesi icin izni geri ac.
            if blocked is not None:
                blocked.chmod(0o700)

fields = [
    "case", "files", "directories", "depth", "permission_case",
    "repeat", "real_s", "user_s", "sys_s", "total_bytes",
    "expected_bytes", "error_count", "correct",
]

with (OUT / "results.csv").open(
    "w", newline="", encoding="utf-8"
) as handle:
    writer = csv.DictWriter(handle, fieldnames=fields, lineterminator="\n")
    writer.writeheader()

    for row in rows:
        formatted = dict(row)
        for field in ("real_s", "user_s", "sys_s"):
            formatted[field] = f"{row[field]:.6f}"
        writer.writerow(formatted)

summary_fields = [
    "case", "files", "directories", "depth", "permission_case",
    "repeats", "mean_real_s", "mean_user_s", "mean_sys_s",
    "min_real_s", "max_real_s", "errors_per_run", "all_correct",
]

with (OUT / "summary.csv").open(
    "w", newline="", encoding="utf-8"
) as handle:
    writer = csv.DictWriter(handle, fieldnames=summary_fields, lineterminator="\n")
    writer.writeheader()

    for case, _, _, _ in cases:
        group = [row for row in rows if row["case"] == case]
        first = group[0]

        mean_real = statistics.mean(r["real_s"] for r in group)
        mean_user = statistics.mean(r["user_s"] for r in group)
        mean_sys = statistics.mean(r["sys_s"] for r in group)
        min_real = min(r["real_s"] for r in group)
        max_real = max(r["real_s"] for r in group)

        writer.writerow({
            "case": case,
            "files": first["files"],
            "directories": first["directories"],
            "depth": first["depth"],
            "permission_case": first["permission_case"],
            "repeats": len(group),
            "mean_real_s": f"{mean_real:.6f}",
            "mean_user_s": f"{mean_user:.6f}",
            "mean_sys_s": f"{mean_sys:.6f}",
            "min_real_s": f"{min_real:.6f}",
            "max_real_s": f"{max_real:.6f}",
            "errors_per_run": ";".join(
                str(r["error_count"]) for r in group
            ),
            "all_correct": (
                "yes"
                if all(r["correct"] == "yes" for r in group)
                else "no"
            ),
        })

readme = """# E2 - Directory traversal experiment

## Method
- Independent variables: regular-file count (100, 1000, 10000)
  and maximum directory depth (1, 5, 10).
- Three measured runs per configuration, after one unmeasured warm-up.
- Each regular file contains 256 bytes. No hard links or symbolic links
  are used in these E2 fixtures.
- Files are distributed round-robin across the root and nested directories.
- Depth is the number of edges from the root to the deepest directory.
- Directory counts include the root; file/directory counts are fixture
  inventory counts measured before permissions are restricted.
- Wall time includes minishell startup, command parsing, fork, mydu,
  output collection and shell exit. It is not an isolated mydu timer.
- User and system CPU times include the minishell process and its waited
  child processes. Tree creation and warm-up are outside measured runs.
- Timing uses Python perf_counter; CPU times use RUSAGE_CHILDREN.
- These are warm-cache measurements; caches are not forcibly cleared.
- The same minishell binary and environment are used throughout.
- LC_ALL=C keeps diagnostics and decimal formatting consistent.
- No fsync or physical-disk throughput measurement is performed.

## Permission-error case
An additional 1000-file, depth-5 tree has its deepest directory set
to mode 000. The experiment runs without root privileges.
The inaccessible files remain part of the fixture inventory, but their
sizes are excluded from the expected partial total.
Each measured run must produce exactly one path error containing
"Permission denied", and must still print the correct partial total.
The general partial-total warning is not counted as a second error.

The minishell is explicitly sent exit after mydu. Its process exit status
does not represent the builtin's status; totals and stderr are checked
separately.

## Artifacts
- results.csv: all 30 measured runs.
- summary.csv: per-case means, wall-time range and correctness.
- ortam.txt: environment, source revision and binary hash.
- raw/: stdout, stderr and timings for each measured run.
- run_e2.sh: reproducible fixture generation and measurement.

## Reproduction
From the repository root:

```bash
make
bash doc/e2/run_e2.sh
```

Temporary trees are removed at the end. Existing result artifacts in this
directory are overwritten when the experiment is repeated.
"""

(OUT / "README.md").write_text(readme, encoding="utf-8")

print(f"\nSonuclar: {OUT}")
print(f"Toplam: {len(rows)} olcum")

if failed:
    sys.exit("HATA: En az bir olcum beklenen sonucu vermedi.")

print("Tum olcumlerin boyut ve hata sayisi kontrolleri gecti.")
PY
