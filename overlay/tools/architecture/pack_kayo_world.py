#!/usr/bin/env python3
"""Package a locally authored FPL/FPH/FPM pack and its original placement manifest."""
import argparse
import struct
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("fpl", type=Path)
p.add_argument("placements", type=Path)
p.add_argument("output", type=Path)
p.add_argument("--type", type=int, required=True)
p.add_argument("--level", type=int, default=0)
p.add_argument("--kit", action="store_true", help="package KWKIT1 tile-to-mesh rules instead of placements")
p.add_argument("--full-layout", type=lambda x: int(x, 0), help="exact live WORLD KAYO layout signature from the diagnostic report")
a = p.parse_args()
if not 0 <= a.type < 2**31 or not 0 <= a.level < 2**31:
    p.error("invalid level identity")
if a.full_layout is not None and not 0 < a.full_layout < 2**64:
    p.error("invalid layout signature")
if a.kit and a.full_layout is not None:
    p.error("--kit and --full-layout are mutually exclusive")
if not a.kit and a.full_layout is None and a.type != 0:
    p.error("dungeon scene requires --full-layout")
header = 16 if a.kit else 28 if a.full_layout is not None else 20
if a.fpl.stat().st_size + a.placements.stat().st_size + header > 16 * 1024**2:
    p.error("package exceeds 16 MiB")
fpl = a.fpl.read_bytes()
placements = a.placements.read_bytes()
if fpl[:4] not in (b"FPL1", b"FPL2", b"FPH1", b"FPM1") or not placements.startswith(b"KWKIT1 " if a.kit else b"KWPLAC1 "):
    p.error("expected FPL1/FPL2/FPH1/FPM1 and KWPLAC1/KWKIT1")
if len(placements) > 1024**2 or a.output.suffix.lower() != ".bin":
    p.error("placement size or output extension invalid")
with a.output.open("xb") as out:
    if a.kit:
        out.write(struct.pack("<4sIII", b"KWK1", a.type, len(fpl), len(placements)))
    else:
        out.write(struct.pack("<4sIIII", b"KWP2" if a.full_layout is not None else b"KWP1", a.type, a.level, len(fpl), len(placements)))
    if a.full_layout is not None:
        out.write(struct.pack("<Q", a.full_layout))
    out.write(fpl)
    out.write(placements)
