# Copyright (C) 2026 Berk Kivircik.
# SPDX-License-Identifier: GPL-3.0-only
"""Run in a Visual Studio x64 developer prompt with --output NEW_DIRECTORY.

Measures native control operations in isolated, hidden test windows on Windows.
Both builds execute the same harness from this checkout. The baseline uses
source from the pinned 1.7.8 commit. No user settings or clipboard are accessed.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path
import platform
import shutil
import statistics
import subprocess
import zipfile


ROOT = Path(__file__).resolve().parents[3]
BASE = "aac907719e9161b4e43fe144714b8af147029404"
TEST = Path(__file__).with_name("LayoutBenchmark.cpp").resolve()
CFLAGS = ("/nologo /std:c++20 /EHsc /MP4 /O2 /utf-8 /DUNICODE /D_UNICODE /DNDEBUG "
          "/D_CRT_SECURE_NO_DEPRECATE /DSCI_OWNREGEX /DSCI_NAMESPACE "
          "/DBOOST_REGEX_STANDALONE /Iscintilla/include /Iscintilla/src "
          "/Iboostregex /IPowerEditor/src").split()
LIBS = "user32 gdi32 imm32 ole32 oleaut32 advapi32 uuid msimg32 psapi".split()
WORKLOADS = {"plain": 100000, "paragraphs": 10000, "nested": 1000}


def archive_baseline(out: Path) -> Path:
    archive = out / "baseline-source.zip"
    subprocess.run(["git", "archive", "--format=zip", "-o", archive, BASE, "--",
                    "scintilla/include", "scintilla/src", "scintilla/win32", "boostregex",
                    "PowerEditor/src/NoteQuDocument.h", "PowerEditor/src/NoteQuSidecar.h",
                    "PowerEditor/src/MISC/sha2"], cwd=ROOT, check=True)
    source = out / "v1"
    with zipfile.ZipFile(archive) as z:
        z.extractall(source)
    return source


def build(root: Path, dest: Path, baseline: bool) -> Path:
    dest.mkdir()
    sources = [*sorted((root / "scintilla/src").glob("*.cxx")),
               *sorted((root / "boostregex").glob("*.cxx"))]
    sources.extend(root / "scintilla/win32" / f"{name}.cxx" for name in
                   ("HanjaDic", "PlatWin", "ListBox", "SurfaceGDI", "SurfaceD2D", "ScintillaWin"))
    sources.extend([root / "PowerEditor/src/MISC/sha2/sha-256.cpp", TEST])
    opts = [*CFLAGS, *(["/DNOTEQU_BASELINE"] if baseline else [])]
    with (dest / "build.log").open("w", encoding="utf-8") as log:
        subprocess.run(["cl", *opts, "/c", f"/Fo{dest}\\", *sources], cwd=root, check=True,
                       stdout=log, stderr=subprocess.STDOUT)
        executable = dest / "benchmark.exe"
        subprocess.run(["link", "/nologo", f"/OUT:{executable}", *sorted(dest.glob("*.obj")),
                        *(f"{lib}.lib" for lib in LIBS)], cwd=root, check=True,
                       stdout=log, stderr=subprocess.STDOUT)
    return executable


def measure(executable: Path, output: Path, workload: str, mode: str) -> dict:
    command = [executable, workload]
    if mode in {"paste", "legacy"}:
        command.append(mode)
    with output.open("w", encoding="ascii") as stream:
        subprocess.run(command, cwd=executable.parent, check=True, stdout=stream)
    with output.open(encoding="ascii") as stream:
        rows = list(csv.DictReader(stream))
    if [int(row["sample"]) for row in rows] != list(range(6)):
        raise RuntimeError(f"Incomplete measurements in {output.name}")
    return {key: statistics.median(float(row[key]) for row in rows[1:])
            for key in rows[0] if key != "sample"}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    if not shutil.which("cl") or not shutil.which("link"):
        parser.error("Run from a Visual Studio x64 developer prompt.")
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    candidate = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    dirty = subprocess.check_output(["git", "status", "--porcelain", "--", "scintilla", "boostregex",
                                     "PowerEditor/src"], cwd=ROOT, text=True)
    engines = {"baseline": build(archive_baseline(out), out / "baseline", True),
               "candidate": build(ROOT, out / "candidate", False)}
    report = {
        "platform": platform.platform(),
        "baseline": BASE,
        "candidate_head": candidate,
        "local_changes": bool(dirty),
        "compiler_flags": CFLAGS,
        "binaries": {name: hashlib.sha256(binary.read_bytes()).hexdigest() for name, binary in engines.items()},
        "method": [
            "Native hidden Win32 GDI control, 800 by 450 pixels, 13 pt. Timings include WM_PRINTCLIENT.",
            "Each mode runs in a new process. Discard sample zero and take the median of five warm samples.",
            "Baseline and legacy read V1 using the same body and character ranges. Candidate reads V2.",
            "V2 paragraphs have 6 pt indent, 125% spacing and rotating alignment. V2 lists have three levels.",
            "Open reads a local synthetic document, validates it, installs its content and paints.",
            "Insert uses SCI_REPLACESEL and SetState. Paste uses the decoded in-memory fragment on the candidate only.",
            "Reset clears bold on five bytes. Typing inserts one character. Wrap enables word wrapping and paints.",
            "Scroll performs ten viewport jumps. Peak is process peak working set for the common operations.",
        ],
        "workloads": {},
    }
    for workload, lines in WORKLOADS.items():
        samples = []
        for pair in range(2):
            measurements = {}
            # Reverse the order in the second trial to check for repeatable regressions.
            order = ["baseline", "candidate"] if not pair else ["candidate", "baseline"]
            for mode in [*order, "legacy", "paste"]:
                binary = engines.get(mode, engines["candidate"])
                output = out / f"{workload}-{pair + 1}-{mode}.csv"
                measurements[mode] = measure(binary, output, workload, mode)
            baseline = measurements["baseline"]
            measurements["changes_percent"] = {
                mode: {key: round(100 * (measurements[mode][key] / value - 1), 2)
                       for key, value in baseline.items()} for mode in ("candidate", "legacy")
            }
            samples.append(measurements)
        flags = [key for key in samples[0]["baseline"]
                 if all(sample["changes_percent"]["candidate"][key] > (15 if key == "peak_bytes" else 10)
                        for sample in samples)]
        report["workloads"][workload] = {"lines": lines, "trials": samples, "review": flags}
        print(workload, "review", flags, flush=True)
    (out / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
