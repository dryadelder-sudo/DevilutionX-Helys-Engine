"""Repair the reviewed HWM1 sniper's missing receiver-to-barrel connection.

Run against the original 0.9.14–0.9.16 low-poly HWM1, not a Blender scene:
python tools/repair_two_fronts_sniper.py original.hwm repaired.hwm
Adds only an original low-poly stepped sleeve to the existing credited mesh.
"""
import hashlib
import math
import struct
import sys
from pathlib import Path

SOURCE_GIT_BLOB_SHA1 = "f6ebad741b6f0fe39c480be6be8acac41a721c6a"
# The Git blob hash identifies the exact reviewed original bytes.
def repair(data):
    git_blob = hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()
    if git_blob != SOURCE_GIT_BLOB_SHA1:
        raise ValueError("unexpected original sniper HWM1")
    magic, count, *pivot = struct.unpack_from("<4sH3h", data)
    if magic != b"HWM1" or count != 2015 or len(data) != 12 + count*19:
        raise ValueError("unexpected HWM1 layout")
    # Barrel center from the existing geometry; span overlaps receiver and
    # narrow barrel so no empty forward interval remains.
    sides = 10
    sections = [(-.075,.017),(.095,.017),(.125,.012),(.160,.008)]
    rings = [[(round((.0005+radius*math.cos(2*math.pi*i/sides))*16384),
               round(y*16384),
               round((.0235+radius*math.sin(2*math.pi*i/sides))*16384))
              for i in range(sides)] for y,radius in sections]
    faces = []
    def add(a,b,c):
        faces.append(struct.pack("<B9h",0,*a,*b,*c))
    for a,b in zip(rings,rings[1:]):
        for i in range(sides):
            j=(i+1)%sides
            add(a[i],a[j],b[j])
            add(a[i],b[j],b[i])
    for ring,y,reverse in [(rings[0],sections[0][0],True),(rings[-1],sections[-1][0],False)]:
        center=(round(.0005*16384),round(y*16384),round(.0235*16384))
        for i in range(sides):
            j=(i+1)%sides
            add(center,ring[j] if reverse else ring[i],ring[i] if reverse else ring[j])
    assert count+len(faces)<=2200
    return struct.pack("<4sH3h",magic,count+len(faces),*pivot)+data[12:]+b"".join(faces)

if __name__=="__main__":
    if len(sys.argv)!=3: raise SystemExit(__doc__)
    source,target=map(Path,sys.argv[1:])
    if source.resolve()==target.resolve(): raise SystemExit("use a new output file")
    target.write_bytes(repair(source.read_bytes()))
