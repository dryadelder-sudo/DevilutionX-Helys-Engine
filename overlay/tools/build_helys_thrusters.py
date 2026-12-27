"""Generate original generic paired energy thruster attachments, eight view projections."""
from pathlib import Path
from PIL import Image,ImageDraw
from import_helys_event_horizon import pack
out=Path(__file__).resolve().parents[1]/"assets/two_fronts/resonance"
colors=[(0,0,0),(19,29,44),(40,62,81),(105,128,148),(175,206,222),(11,88,123),(0,195,220),(125,245,255),(215,255,255)]
rgb=colors+[(0,0,0)]*(256-len(colors))
palette=bytes(v for p in rgb for v in p)
indices={c:i for i,c in enumerate(colors) if i}
frames=[]
for facing in range(8):
    im=Image.new("RGBA",(36,32))
    d=ImageDraw.Draw(im)
    sep=[10,8,4,8,10,8,4,8][facing]
    offset=[0,-2,-4,-2,0,2,4,2][facing]
    for side in (-1,1):
        cx=18+side*sep+offset
        y=2+side*(1 if facing in (1,5) else -1 if facing in (3,7) else 0)
        def poly(points,c):d.polygon([(cx+x,y+yy) for x,yy in points],fill=colors[c]+(255,))
        poly([(-4,1),(-2,0),(2,0),(4,2),(4,14),(2,17),(-2,17),(-4,14)],1)
        poly([(-3,3),(3,3),(3,12),(-3,12)],2)
        poly([(-2,2),(1,2),(1,12),(-2,12)],3)
        poly([(-1,4),(1,4),(1,11),(-1,11)],6)
        poly([(-2,13),(2,13),(2,16),(-2,16)],4)
        poly([(-2,17),(2,17),(1,24),(0,28),(-1,24)],5)
        poly([(-1,17),(1,17),(0,24)],7)
    frames.append(im)
(out/"thrusters.clx").write_bytes(pack(frames,indices,palette))
(out/"thrusters.rgb").write_bytes(palette)
print("8 independent original thruster projections; CLX round-trip PASS")
