#!/usr/bin/env python3
"""Stage a genuinely unsigned APK and verify immutable Android payload bytes."""
import argparse
import copy
import hashlib
import shutil
import zipfile
from pathlib import Path


def is_signature(name):
    parts = name.upper().split("/")
    return len(parts) == 2 and parts[0] == "META-INF" and (
        parts[1] == "MANIFEST.MF" or parts[1].startswith("SIG-")
        or parts[1].endswith((".SF", ".RSA", ".DSA", ".EC"))
    )


def payload(apk, require_unsigned=False):
    """Fingerprint every non-signature member, rejecting duplicates/corruption."""
    with zipfile.ZipFile(apk) as z:
        names = z.namelist()
        if len(set(names)) != len(names):
            raise ValueError("Duplicate APK entries")
        if require_unsigned and any(is_signature(name) for name in names):
            raise ValueError("Unsigned staging file contains JAR signatures")
        if require_unsigned:
            with open(apk, "rb") as f:
                # The signing block ends immediately before the central directory.
                f.seek(z.start_dir - 16)
                if f.read(16) == b"APK Sig Block 42":
                    raise ValueError("Unsigned staging file contains APK signing block")
        result = {}
        for info in z.infolist():
            if is_signature(info.filename):
                continue
            with z.open(info) as member:
                h = hashlib.sha256()
                for chunk in iter(lambda: member.read(1024 * 1024), b""):
                    h.update(chunk)
            result[info.filename] = (info.compress_type, info.file_size, h.hexdigest())
        if "AndroidManifest.xml" not in result or "resources.arsc" not in result:
            raise ValueError("Missing Android manifest or resources")
        if result["resources.arsc"][0] != zipfile.ZIP_STORED:
            raise ValueError("resources.arsc must be uncompressed")
        if "lib/arm64-v8a/libdevilutionx.so" not in result:
            raise ValueError("Missing ARM64 engine")
        return result


def compare(original, candidate, require_unsigned=False):
    if payload(original) != payload(candidate, require_unsigned=require_unsigned):
        raise ValueError("APK payload changed during unsigned staging or signing")


def prepare(original, output):
    if Path(original).resolve() == Path(output).resolve():
        raise ValueError("Input and output must be different")
    payload(original)
    # Rebuild the ZIP so the APK signing block is discarded, not just renamed.
    # Preserve the compression method and bytes of all non-signature entries.
    with zipfile.ZipFile(original) as src, zipfile.ZipFile(output, "w") as dst:
        for info in src.infolist():
            if is_signature(info.filename):
                continue
            with src.open(info) as reader, dst.open(copy.copy(info), "w") as writer:
                shutil.copyfileobj(reader, writer)
    compare(original, output, require_unsigned=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["prepare", "compare", "compare-unsigned"])
    parser.add_argument("original")
    parser.add_argument("candidate")
    args = parser.parse_args()
    if args.command == "prepare":
        prepare(args.original, args.candidate)
    else:
        compare(args.original, args.candidate, args.command == "compare-unsigned")
    print("Verified unchanged APK payload:", args.command)


if __name__ == "__main__":
    main()
