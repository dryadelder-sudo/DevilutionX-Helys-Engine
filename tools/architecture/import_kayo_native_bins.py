#!/usr/bin/env python3
"""Materialize credited original FPT1 and palette-free KSC1, no game art."""
import argparse
import hashlib
from pathlib import Path
import struct
import zlib

def git_blob(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dungeontex", type=Path)
    parser.add_argument("hellsky", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    tex = args.dungeontex.read_bytes()
    sky = args.hellsky.read_bytes()
    if git_blob(tex) != "740bb39cb1df17005f8603c0e03ce916b30908b3":
        raise SystemExit("Unexpected texture pack")
    if git_blob(sky) != "bc149616fe61d916cfb8268a91078cfb28a02686":
        raise SystemExit("Unexpected sky pack")
    width, rows = struct.unpack_from("<HH", sky, 4)
    packed, = struct.unpack_from("<I", sky, 776)
    if sky[:4] != b"FPS1" or not 0 < rows <= width <= 1024 or packed != len(sky)-780:
        raise SystemExit("Malformed sky header")
    indices = zlib.decompress(sky[780:])
    if len(indices) != width*(4*rows+width) or 0 in indices:
        raise SystemExit("Malformed sky indices")
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output/"dungeontex.bin").write_bytes(tex)
    (args.output/"hellsky.bin").write_bytes(b"KSC1"+sky[4:8]+indices)

if __name__ == "__main__":
    main()
