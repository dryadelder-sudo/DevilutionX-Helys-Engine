from pathlib import Path
from PIL import Image
import zipfile,struct,io,sys
if len(sys.argv)!=3: raise SystemExit('usage: import_two_fronts_weapons.py authorized-TwoFronts.zip output-assets-dir')
z=zipfile.ZipFile(sys.argv[1])
r=Path(sys.argv[2]); r.mkdir(parents=True,exist_ok=True)
# Stable old indices first, then conventional, plasma, resonance, gravity.
tiers=['SonoLaser','Conventional','SonoPlasma','SonoResonance','Gravity']
families=['Pistol','Sniper','Gatling']
def load(n):return Image.open(io.BytesIO(z.read('TwoFronts/Resources/'+n))).convert('RGBA')
def asset(t,f,k):
 if t=='Conventional':
  f={'Sniper':'RIFLE'}.get(f,f.upper()); return load(f'Weapons/Conventional/Amphibious/STR_XTF_AMPHIBIOUS_CONVENTIONAL_{f}_{dict(inventory="inv",floor="floor").get(k,k)}.png')
 if t=='Gravity': return load(f'Weapons/{t}/{"Rifle" if f=="Sniper" else f}/{k}.png')
 return load(f'Weapons/{t}/{f}/{"weapon_" if f=="Gatling" else ""}{k}.png')
def fit(im,w,h):
 box=im.getbbox();im=im.crop(box);im.thumbnail((w-2,h-2),Image.Resampling.NEAREST)
 out=Image.new('RGBA',(w,h));out.paste(im,((w-im.width)//2,(h-im.height)//2));return out
inv=[];floor=[];vm=[];projectiles=[]
for t in tiers:
 for f in families:
  inv.append(fit(asset(t,f,'inventory'),28,28 if f=='Pistol' else 56))
  floor.append(asset(t,f,'floor'))
  vm.append(asset(t,f,'hand_'+('0' if f=='Gatling' and t!='Gravity' else '7')))
# Source projectile sprites are rows of 35 small 3x3 images. Select a nontransparent
# central frame and enlarge for 2D and the 3D billboard; gravity has its own art.
for t,n in [('SonoLaser',36),('SonoPlasma',163),('SonoResonance',161),('Gravity',None)]:
 if n is None: im=load('Effects/Gravity/projectile.png')
 else:
  row=load(f'Effects/Combat/Weapon_{n}_Projectiles.png')
  frames=[row.crop((i*3,0,i*3+3,3)) for i in range(35)]
  im=max(frames,key=lambda x:sum(p[3]>0 for p in x.getdata()))
  im=im.resize((12,12),Image.Resampling.NEAREST)
 projectiles.append(fit(im,24,24))
# Use one true PNG-RGB palette derived from all imported assets (preserve alpha separately).
ims=inv+floor+vm+projectiles
colors=[p[:3] for im in ims for p in im.getdata() if p[3]]
sample=Image.new('RGB',(len(colors),1));sample.putdata(colors)
pal=sample.quantize(colors=255,method=Image.Quantize.MEDIANCUT).getpalette()[:765]
rgb=[(0,0,0)]+[tuple(pal[i:i+3]) for i in range(0,len(pal),3)]
rgb+= [(0,0,0)]*(256-len(rgb))
from functools import lru_cache
@lru_cache(None)
def closest(c):return min(range(1,256),key=lambda i:sum((c[k]-rgb[i][k])**2 for k in range(3)))
def frame(im):
 w,h=im.size; p=im.load(); out=bytearray(struct.pack('<HHH',6,w,h))
 for y in range(h-1,-1,-1):
  vals=[closest(p[x,y][:3]) if p[x,y][3] else -1 for x in range(w)]
  i=0
  while i<w:
   v=vals[i]; j=i+1
   while j<w and vals[j]==v and j-i<(127 if v<0 else 63):j+=1
   out.append(j-i if v<0 else 191-(j-i))
   if v>=0:out.append(v)
   i=j
 return bytes(out)
def lst(images):
 frames=[frame(i) for i in images]; o=4*(len(frames)+2); offsets=[o]
 for f in frames:offsets.append(offsets[-1]+len(f))
 return struct.pack('<'+'I'*(len(offsets)+1),len(frames),*offsets)+b''.join(frames)
def sheet(images):
 lists=[lst([i]) for i in images];o=4*len(lists); offsets=[]
 for x in lists:offsets.append(o);o+=len(x)
 return struct.pack('<'+'I'*len(offsets),*offsets)+b''.join(lists)
(r/'inventory.clx').write_bytes(lst(inv))
(r/'floor_items.clx').write_bytes(sheet(floor))
(r/'viewmodels.clx').write_bytes(lst(vm))
(r/'palette.rgb').write_bytes(bytes(c for p in rgb for c in p))
for i,im in enumerate(projectiles): (r/f'projectile{i}.clx').write_bytes(lst([im]*16))
print('15 inventory/floor/viewmodel sprites; 4 projectile sprites')
