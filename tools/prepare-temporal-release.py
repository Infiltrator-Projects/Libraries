#!/usr/bin/env python3
"""Maintainer-only. Refresh the manual and lossless test arguments before release."""
# SPDX-License-Identifier: GPL-3.0-or-later
import base64
import hashlib
import json
from pathlib import Path
import subprocess
import sys

root = Path.cwd()
manifest = json.loads(Path("SOURCE-MANIFEST.json").read_text(encoding="utf-8"))
repo = manifest["repository"]
kind = manifest["kind"]
assert kind in ("calendar", "clock") and repo.split("-", 1)[1].lower() == manifest["id"]
# Ensure literal build metadata is kept in sync with its source.
metadata = subprocess.check_output(["bash", "-eu", "-c",
    '. common/tools/temporal-metadata.sh; printf "%s\\n" "$repository" "$name" "${build_deps[*]}"'], text=True)
if metadata.splitlines() != [repo, manifest["name"], " ".join(manifest["build_dependencies"])]:
    raise ValueError("Makefile disagrees with source manifest")

def argument(v):
    if v is None:
        return "__NULL__"
    if isinstance(v, str):
        if "\0" in v:
            raise ValueError("NUL in a test argument")
        return v
    return json.dumps(v, allow_nan=False, separators=(",",":"))

files = [Path("Makefile"), Path("SOURCE-MANIFEST.json"), Path("docs/GUIDE.json"), Path("docs/GUIDE.pdf")]
if sys.argv[1:] == ["--keep-manual"]:
    if not files[-1].read_bytes().startswith(b"%PDF-"):
        raise ValueError("Invalid manual")
elif len(sys.argv)==1:
    subprocess.run(["bash", "common/documentation-tools/temporal-guide.sh", kind, str(files[-1]), str(root)], check=True)
else:
    raise SystemExit("Use no options to refresh all release inputs, or --keep-manual for unchanged documentation")
for src in sorted(Path("tests").glob("*-cases.json")):
    cases = json.loads(src.read_text(encoding="utf-8"))
    records = [str(len(cases))]
    for case in cases:
        values = [case["op"]] + case["args"] + case["expected"]
        data = "".join(argument(v)+"\0" for v in values)
        records.append(base64.b64encode(data.encode()).decode("ascii"))
    args = Path(str(src)+".args")
    args.write_text("\n".join(records)+"\n", encoding="ascii")
    files += [src, args]
Path("docs/RELEASE.sha256").write_text("".join(
    f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p}\n" for p in files), encoding="ascii")
