"""Derive indexed directional field coverage from the original Helys CLX and palette."""
from pathlib import Path
import struct
import sys
p=Path(sys.argv[1])
palette=(p/'palette.rgb').read_bytes()
b=(p/'field.clx').read_bytes(); n=struct.unpack_from('<I',b)[0]; offs=struct.unpack_from('<'+'I'*(n+1),b,4)
data=[]
# Original approved shield artwork, deterministic projection of the two states.
for direction in range(8):
 scale=(100,72,22,72,100,72,22,72)[direction]
 for a,z in zip(offs,offs[1:]):
  h,w,ht=struct.unpack_from('<HHH',b,a); pixels=[];i=a+h
  while i<z:
   c=b[i];i+=1
   if c<128:pixels.extend([-1]*c)
   else:pixels.extend([b[i]]*(191-c));i+=1
  assert len(pixels)==w*ht
  nw=max(1,(w*scale+50)//100)
  frame=bytearray(struct.pack('<HHH',6,nw,ht))
  for y in range(ht):
   row=[pixels[y*w+min(w-1,((2*x+1)*w)//(2*nw))] for x in range(nw)]
   if direction>=4:row.reverse()
   # Indexed world fallback cannot retain RGBA; sparse energy coverage
   # exposes the actor/background while preserving the original metal rim.
   for x,v in enumerate(row):
    if v<0:continue
    red,green,blue=palette[v*3:v*3+3]
    if max(green,blue)-red>=22 and min(green,blue)>=30 and max(green,blue)<190:
     if (x+y)%2==0 or (x%4==1 and y%4==0):row[x]=-1
   x=0
   while x<nw:
    v=row[x];j=x+1;limit=127 if v<0 else 63
    while j<nw and row[j]==v and j-x<limit:j+=1
    frame.append(j-x if v<0 else 191-(j-x))
    if v>=0:frame.append(v)
    x=j
  data.append(frame)
offsets=[4*(len(data)+2)]
for d in data:offsets.append(offsets[-1]+len(d))
(p/'field_directions.clx').write_bytes(struct.pack('<'+'I'*(len(offsets)+1),len(data),*offsets)+b''.join(data))
