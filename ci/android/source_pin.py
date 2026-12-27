"""Read the single immutable public-overlay commit pin for Android CI."""
import json
from pathlib import Path
import re
import sys


def source_pin(manifest):
    pin = json.loads(Path(manifest).read_text())["public_commit"]
    if not isinstance(pin, str) or re.fullmatch(r"[0-9a-f]{40}", pin) is None:
        raise ValueError("public_commit must be a full lowercase Git SHA-1")
    return pin


if __name__ == "__main__":
    print(source_pin(sys.argv[1]))
