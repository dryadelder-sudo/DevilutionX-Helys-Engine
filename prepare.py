#!/usr/bin/env python3
"""Materialize the Helys overlay from a verified upstream archive."""
import hashlib
from pathlib import Path, PurePosixPath
import shutil
import stat
import sys
import zipfile

EXPECTED = "9cae7ba13a467371235a8d3563dd41db27cfc8f0c3424016dcddbc5c39d80857"
if len(sys.argv) != 3:
    raise SystemExit("Usage: python3 prepare.py upstream.zip new-engine-directory")
archive, out = Path(sys.argv[1]), Path(sys.argv[2])
if hashlib.sha256(archive.read_bytes()).hexdigest() != EXPECTED:
    raise SystemExit("Upstream archive SHA-256 mismatch")
if out.exists():
    raise SystemExit("Use a new output directory")
out.mkdir(parents=True)
try:
    with zipfile.ZipFile(archive) as z:
        for info in z.infolist():
            parts = PurePosixPath(info.filename).parts
            if len(parts) < 2:
                continue
            if parts[0] != "diablo-first-person" or ".." in parts or "\\" in info.filename:
                raise ValueError(f"Unsafe archive entry: {info.filename}")
            rel = PurePosixPath(*parts[1:])
            if rel.parts[0] == ".github" or rel.suffix.lower() in {".pfx", ".jks", ".keystore", ".mpq"}:
                continue
            if rel.as_posix().startswith("android-project/app/src/main/static-assets/architecture/"):
                continue  # Retired Clay catalog; never copy it from the pinned baseline.
            if stat.S_ISLNK(info.external_attr >> 16):
                raise ValueError(f"Unexpected symlink: {info.filename}")
            dst = out.joinpath(*rel.parts)
            if info.is_dir():
                dst.mkdir(parents=True, exist_ok=True)
            else:
                dst.parent.mkdir(parents=True, exist_ok=True)
                with z.open(info) as inp, dst.open("wb") as file:
                    shutil.copyfileobj(inp, file)
    repo = Path(__file__).resolve().parent
    if (repo / "HELYS-NOTICE.txt").read_bytes() != (repo / "overlay" / "HELYS-NOTICE.txt").read_bytes():
        raise ValueError("Helys attribution notice copies differ")
    shutil.copytree(repo / "overlay", out, dirs_exist_ok=True)
    shutil.copy2(repo / "LICENSE.md", out / "LICENSE.md")
    shutil.copytree(repo / "notices", out / "HELYS-NOTICES", dirs_exist_ok=True)
    print(f"Prepared: {out}")
except Exception:
    shutil.rmtree(out)
    raise
