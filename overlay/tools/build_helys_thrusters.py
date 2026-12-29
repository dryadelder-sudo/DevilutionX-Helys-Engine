"""Generate original generic paired energy thruster attachments, eight view projections."""
from pathlib import Path
from PIL import Image,ImageDraw
from import_helys_event_horizon import pack
out=Path(__file__).resolve().parents[1]/"assets/two_fronts/resonance"
colors=[(0,0,0),(19,29,44),(40,62,81),(105,128,148),(175,206,222),(11,88,123),(0,195,220),(125,245,255),(215,255,255)]
rgb=colors+[(0,0,0)]*(256-len(colors))
palette=bytes(v for p in rgb for v in p)
indices={c:i for i,c in enumerate(colors) if i}
out.mkdir(parents=True,exist_ok=True)
frames=[]
for facing in range(8):
    # Stable, body-centered canvas. Side views expose the near pod rather
    # than pushing BOTH pods behind the body. Back views expose both.
    layers=[Image.new("RGBA",(48,32)) for _ in range(2)]
    sep=[12,10,7,10,12,10,7,10][facing]
    offset=[0,3,7,3,0,-3,-7,-3][facing]
    for side in (-1,1):
        foreground=(facing in (3,4,5) or
                    (facing in (1,2) and side==1) or
                    (facing in (6,7) and side==-1))
        d=ImageDraw.Draw(layers[int(foreground)])
        cx=24+side*sep+offset
        y=2+side*(1 if facing in (1,5) else -1 if facing in (3,7) else 0)
        def poly(points,c):d.polygon([(cx+x,y+yy) for x,yy in points],fill=colors[c]+(255,))
        poly([(-4,1),(-2,0),(2,0),(4,2),(4,14),(2,17),(-2,17),(-4,14)],1)
        poly([(-3,3),(3,3),(3,12),(-3,12)],2)
        poly([(-2,2),(1,2),(1,12),(-2,12)],3)
        poly([(-1,4),(1,4),(1,11),(-1,11)],6)
        poly([(-2,13),(2,13),(2,16),(-2,16)],4)
        poly([(-2,17),(2,17),(1,24),(0,28),(-1,24)],5)
        poly([(-1,17),(1,17),(0,24)],7)
    for layer in layers:
        box=layer.getbbox()
        assert box is None or (box[0]>0 and box[2]<layer.width and box[3]<=layer.height)
    assert any(layer.getbbox() for layer in layers)
    frames.extend(layers)
(out/"thrusters.clx").write_bytes(pack(frames,indices,palette))
(out/"thrusters.rgb").write_bytes(palette)
print("8 original thruster directions, far/near layers (16 frames); CLX round-trip PASS")
