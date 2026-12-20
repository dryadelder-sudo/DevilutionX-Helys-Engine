#!/usr/bin/env python3
"""Verify the exact project attribution in prepared source and release archives."""
import argparse
import io
from pathlib import Path
import tarfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
NAME = "HELYS-NOTICE.txt"
WIN = "Packaging/resources/LICENSE.HELYS-NOTICE.txt"

def require_equal(actual, expected, label):
    if actual != expected:
        raise SystemExit(f"Helys attribution mismatch: {label}")

def check_source_zip(z, expected):
    require_equal(z.read(f"diablo-first-person/{NAME}"), expected, "source archive")
    require_equal(z.read(f"diablo-first-person/{WIN}"), expected, "Windows package resource")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apk", type=Path)
    parser.add_argument("--kit", type=Path)
    parser.add_argument("--source-zip", type=Path)
    parser.add_argument("--windows-zip", type=Path)
    args = parser.parse_args()
    expected = (ROOT / NAME).read_bytes()
    if not expected or b"dryadelder-sudo" not in expected:
        raise SystemExit("Helys attribution missing or incomplete")
    require_equal((ROOT / WIN).read_bytes(), expected, "prepared Windows notice")
    if args.apk:
        with zipfile.ZipFile(args.apk) as z:
            require_equal(z.read(f"assets/engine-notices/{NAME}"), expected, "APK engine notice")
            require_equal(z.read(f"assets/redistribution/{NAME}"), expected, "APK redistribution notice")
    if args.source_zip:
        with zipfile.ZipFile(args.source_zip) as z:
            check_source_zip(z, expected)
    if args.kit:
        with tarfile.open(args.kit, "r:gz") as t:
            with t.extractfile(f"notices/{NAME}") as notice:
                require_equal(notice.read(), expected, "recipient kit notice")
            with t.extractfile("engine-source.zip") as source:
                with zipfile.ZipFile(io.BytesIO(source.read())) as z:
                    check_source_zip(z, expected)
    if args.windows_zip:
        with zipfile.ZipFile(args.windows_zip) as z:
            hits = [n for n in z.namelist()
                    if n == "LICENSE/LICENSE.HELYS-NOTICE.txt"
                    or n.endswith("/LICENSE/LICENSE.HELYS-NOTICE.txt")]
            if len(hits) != 1:
                raise SystemExit("Missing or ambiguous Windows Helys attribution")
            require_equal(z.read(hits[0]), expected, "Windows distribution")
    print("Helys attribution checks passed.")

if __name__ == "__main__":
    main()
