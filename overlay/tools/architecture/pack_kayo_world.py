#!/usr/bin/env python3
"""Package a locally authorized FPL pack and its original placement manifest."""
import argparse
import struct
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("fpl", type=Path)
p.add_argument("placements", type=Path)
p.add_argument("output", type=Path)
p.add_argument("--type", type=int, required=True)
p.add_argument("--level", type=int, required=True)
a = p.parse_args()
if not 0 <= a.type < 2**31 or not 0 <= a.level < 2**31:
    p.error("invalid level identity")
if a.fpl.stat().st_size + a.placements.stat().st_size + 20 > 16 * 1024**2:
    p.error("package exceeds 16 MiB")
fpl = a.fpl.read_bytes()
placements = a.placements.read_bytes()
if fpl[:4] not in (b"FPL1", b"FPL2") or not placements.startswith(b"KWPLAC1 "):
    p.error("expected FPL1/FPL2 and KWPLAC1")
if len(placements) > 1024**2 or a.output.suffix.lower() != ".bin":
    p.error("placement size or output extension invalid")
with a.output.open("xb") as out:
    out.write(struct.pack("<4sIIII", b"KWP1", a.type, a.level, len(fpl), len(placements)))
    out.write(fpl)
    out.write(placements)
