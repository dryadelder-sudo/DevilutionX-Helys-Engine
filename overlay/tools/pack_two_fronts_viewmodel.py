"""Pack licensed prepared Blender game art into HWM1 camera-space triangle lists.
Run: blender -b <prepared.blend> --python this.py -- <kind> <output.hwm>
Original art authors and licenses: see assets/two_fronts/models/CREDITS.txt.
"""
import bpy,sys,struct,math
from mathutils import Vector
kind,out=sys.argv[sys.argv.index('--')+1:]
limits={'pistol':1800,'sniper':2200,'minigun':1500}
objs=[o for o in bpy.context.scene.objects if o.type=='MESH']
assert objs and kind in limits
for o in objs:
    o.data.calc_loop_triangles()
total=sum(len(o.data.loop_triangles) for o in objs)
ratio=min(1., limits[kind]/total)
for o in objs:
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=o;o.select_set(True)
    if ratio<1:
        mod=o.modifiers.new('HelysMobileLowPoly','DECIMATE');mod.ratio=ratio
        bpy.ops.object.modifier_apply(modifier=mod.name)
    o.data.calc_loop_triangles()
rotor=next((o for o in objs if 'Rotor' in o.name),None)
pivot=rotor.matrix_world.translation if rotor else Vector((0,0,0))
def q(v):
    assert math.isfinite(v) and abs(v)<=1.5
    return round(v*16384)
faces=[]
for o in sorted(objs,key=lambda o:o.name):
    role=1 if o==rotor else 2 if 'Optic' in o.name else 0
    for tri in o.data.loop_triangles:
        verts=[o.matrix_world@o.data.vertices[i].co for i in tri.vertices]
        points=[tuple(q(v) for v in p) for p in verts]
        if len(set(points))<3:continue
        if (Vector(points[1])-Vector(points[0])).cross(Vector(points[2])-Vector(points[0])).length_squared<=0:continue
        faces.append(struct.pack('<B9h',role,*(x for p in points for x in p)))
assert 0<len(faces)<=2500 and (kind!='minigun' or rotor)
with open(out,'wb') as f:f.write(struct.pack('<4sH3h',b'HWM1',len(faces),*(q(v) for v in pivot))+b''.join(faces))
print(kind,'triangles',len(faces),'pivot',list(pivot))
