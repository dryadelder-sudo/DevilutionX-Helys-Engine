from pathlib import Path
import zipfile,io,glob,struct
from PIL import Image
import sys
z=zipfile.ZipFile(sys.argv[1]);r=Path(sys.argv[2])
base='TwoFronts/Resources/Effects/'
groups=[('Combat/ML_',10),('Combat/SP_',10),('Combat/PHOSPHOR_',8),('Gravity/impact',8),('Atmosphere/Smoke_0_',4)]
ims=[]
for name,count in groups:
 frames=[]
 for i in range(count):
  n=base+name+(str(i) if 'Smoke' in name else f'{i:02d}')+'.png'
  im=Image.open(io.BytesIO(z.read(n))).convert('RGBA')
  # Preserve original canvas relative positions between frames, crop union.
  frames.append(im)
 boxes=[im.getbbox() for im in frames if im.getbbox()]
 box=(min(b[0] for b in boxes),min(b[1] for b in boxes),max(b[2] for b in boxes),max(b[3] for b in boxes))
 for i,im in enumerate(frames):
  im=im.crop(box);im=im.resize((max(1,round(im.width*44/max(im.size))),max(1,round(im.height*44/max(im.size)))),Image.Resampling.NEAREST)
  canvas=Image.new('RGBA',(48,48));canvas.paste(im,((48-im.width)//2,(48-im.height)//2));frames[i]=canvas
 ims.append(frames)
colors=[p[:3] for frames in ims for im in frames for p in im.getdata() if p[3]>=32]
sample=Image.new('RGB',(len(colors),1));sample.putdata(colors)
pal=sample.quantize(colors=255).getpalette()[:765];rgb=[(0,0,0)]+[tuple(pal[i:i+3]) for i in range(0,len(pal),3)]
rgb += [(0,0,0)]*(256-len(rgb))
from functools import lru_cache
@lru_cache(None)
def closest(c):return min(range(1,256),key=lambda i:sum((c[k]-rgb[i][k])**2 for k in range(3)))
def frame(im):
 w,h=im.size;p=im.load();out=bytearray(struct.pack('<HHH',6,w,h))
 for y in range(h-1,-1,-1):
  vals=[closest(p[x,y][:3]) if p[x,y][3]>=32 else -1 for x in range(w)];i=0
  while i<w:
   v=vals[i];j=i+1
   while j<w and vals[j]==v and j-i<(127 if v<0 else 63):j+=1
   out.append(j-i if v<0 else 191-(j-i))
   if v>=0:out.append(v)
   i=j
 return bytes(out)
a=r/'assets/two_fronts/sono_laser'
(a/'impact_palette.rgb').write_bytes(bytes(c for p in rgb for c in p))
for i,frames in enumerate(ims):
 fs=[frame(im) for im in frames];o=4*(len(fs)+2);offsets=[o]
 for f in fs:offsets.append(offsets[-1]+len(f))
 (a/f'impact{i}.clx').write_bytes(struct.pack('<'+'I'*(len(offsets)+1),len(fs),*offsets)+b''.join(fs))
