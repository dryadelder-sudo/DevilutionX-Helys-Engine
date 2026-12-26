"""Fail before Android compilation when a reviewed Two Fronts asset is omitted."""
from collections import Counter
from pathlib import Path
import sys


def check_inventory(engine):
    engine = Path(engine)
    assets = engine / "assets"
    expected = {
        file.relative_to(assets).as_posix()
        for file in (assets / "two_fronts").rglob("*")
        if file.is_file()
    }
    if not expected:
        raise ValueError("Two Fronts source assets not found")
    lines = (engine / "CMake/Assets.cmake").read_text().splitlines()
    listed = Counter(line.strip() for line in lines if line.strip().startswith("two_fronts/"))
    missing = expected - listed.keys()
    stale = listed.keys() - expected
    duplicates = {path for path, count in listed.items() if count != 1}
    if missing or stale or duplicates:
        raise ValueError(f"Two Fronts asset inventory mismatch: missing={sorted(missing)}, stale={sorted(stale)}, duplicates={sorted(duplicates)}")
    return len(expected)


if __name__ == "__main__":
    print(f"Two Fronts CMake inventory verified: {check_inventory(sys.argv[1])} files")
