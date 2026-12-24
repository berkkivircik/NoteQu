#!/usr/bin/env python3
"""Exchange a single synthetic document using the native Windows or AppKit test host.

Run 'local' to exercise all stages on the current OS. Cross-platform jobs run
seed, edit and check separately. Only Exchange.notequ goes into the next editor.
"""
# Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
import argparse
from difflib import unified_diff
import hashlib
import json
import locale
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
DOCUMENT = "Exchange.notequ"
FIXTURES = HERE / "fixtures"


def load(path):
    return json.loads(path.read_text(encoding="utf-8"))


def dump(value):
    return json.dumps(value, sort_keys=True, ensure_ascii=False, indent=2) + "\n"


def checksum(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()


def verify(expected, actual):
    """Compare canonical bytes and every reported semantic field, ignoring machine identity."""
    def canonical(manifest):
        return dump({"document": manifest["document"], "sha256": manifest["sha256"]}).splitlines(True)
    difference = list(unified_diff(canonical(expected), canonical(actual), "expected", "observed"))
    if difference:
        raise ValueError("Exchange mismatch:\n" + "".join(difference))
    if actual.get("status", "passed") != "passed":
        raise ValueError("Native exchange stage failed")


def prepare(directory):
    directory.mkdir(parents=True, exist_ok=True)
    if any(directory.iterdir()):
        raise ValueError(f"Expected a new or empty exchange destination at {directory}")


def metadata(runner, stage):
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    version = (ROOT / "PowerEditor/src/resource.h").read_text(encoding="utf-8")
    return {"stage": stage, "os": platform.platform(), "architecture": platform.machine(),
            "locale": locale.getlocale()[0], "revision": revision,
            "app_version": re.search(r'NOTEPAD_PLUS_VERSION\s+L"NoteQu v([^"]+)"', version)[1],
            "runner_sha256": checksum(runner), "evidence": "native automated",
            "host": "AppKit" if sys.platform == "darwin" else "Windows Scintilla"}


def stage_run(stage, runner, output, source=None):
    if sys.platform not in ("win32", "darwin"):
        raise SystemExit("This exchange requires Windows or macOS.")
    prepare(output)
    runner = runner.resolve(strict=True)
    if runner.suffix == ".app":
        runner /= "Contents/MacOS/NoteQu"
    expected = load(FIXTURES / ("exchange-seed.json" if stage == "seed" else "exchange-edit.json"))
    result = metadata(runner, stage)
    result["status"] = "failed"
    result["expected"] = expected["sha256"]
    start = time.monotonic()
    try:
        with tempfile.TemporaryDirectory(prefix="notequ-exchange-") as temporary:
            profile = Path(temporary).resolve() / "test-exchange"
            files = profile / "files"
            files.mkdir(parents=True)
            path = files / DOCUMENT
            if stage != "seed":
                if not source or source.suffix.lower() != ".notequ" or source.stat().st_size > 16384:
                    raise ValueError("Only an isolated synthetic .notequ fixture may be exchanged.")
                required = load(FIXTURES / ("exchange-seed.json" if stage == "edit" else "exchange-edit.json"))
                shutil.copyfile(source, path)
                result["input_sha256"] = checksum(path)
                if result["input_sha256"] != required["sha256"]:
                    raise ValueError("Input does not match the expected synthetic fixture.")
            env = dict(os.environ)
            env.pop("NOTEX_PROFILE", None)
            env["NOTEQU_PROFILE"] = str(profile)
            args = ["--self-test", "exchange-" + stage] if sys.platform == "darwin" else [stage, str(profile)]
            subprocess.run([str(runner), *args], env=env, cwd=profile, check=True, timeout=60)
            result["files"] = sorted(item.name for item in files.iterdir())
            if result["files"] != [DOCUMENT] or path.is_symlink() or not path.is_file():
                raise ValueError(f"Unexpected document inventory {result['files']}")
            result["document"] = load(profile / "report.json")
            result["sha256"] = checksum(path)
            binary = path.read_bytes()
            if not binary.startswith(b"NOTEQUD2") or hashlib.sha256(binary[:-32]).digest() != binary[-32:]:
                raise ValueError("Invalid native document framing or integrity trailer")
            if stage == "check" and result["input_sha256"] != result["sha256"]:
                raise ValueError("A read-only check changed the source")
            verify(expected, {"document": result["document"], "sha256": result["sha256"]})
            shutil.copyfile(path, output / DOCUMENT)
            result["operations"] = ["open" if source else "seed", "undo"]
            if stage == "edit":
                result["operations"] += ["insert nested item", "redo", "renumber"]
            if stage != "check":
                result["operations"] += ["save", "repeat save"]
            result["operations"].append("decode and compare")
            result["status"] = "passed"
    except Exception as error:
        result["error"] = str(error)
        raise
    finally:
        result["seconds"] = round(time.monotonic() - start, 3)
        (output / "manifest.json").write_text(dump(result), encoding="utf-8")
    print(f"PASS {stage} on {result['host']} {result['sha256']}")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    for stage in ("local", "seed", "edit", "check"):
        run = commands.add_parser(stage)
        run.add_argument("--runner", type=Path, required=True, help="notequ-exchange.exe or NoteQu.app")
        run.add_argument("--output", type=Path, required=True)
        if stage in ("edit", "check"):
            run.add_argument("--input", type=Path, required=True)
    compare = commands.add_parser("verify")
    compare.add_argument("expected", type=Path)
    compare.add_argument("actual", type=Path)
    args = parser.parse_args()
    if args.command == "verify":
        verify(load(args.expected), load(args.actual))
        print("PASS matching document semantics and bytes")
    elif args.command == "local":
        prepare(args.output)
        stage_run("seed", args.runner, args.output / "seed")
        edited = stage_run("edit", args.runner, args.output / "edit", args.output / "seed" / DOCUMENT)
        checked = stage_run("check", args.runner, args.output / "check", args.output / "edit" / DOCUMENT)
        verify(edited, checked)
    else:
        stage_run(args.command, args.runner, args.output, getattr(args, "input", None))


if __name__ == "__main__":
    main()
