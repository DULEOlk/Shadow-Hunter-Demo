import bpy as b
from math import *
from pathlib import Path
from mathutils import Vector
out=Path(__file__).resolve().parents[1]/'美术素材'/'Hunter'
out.mkdir(exist_ok=True)
b.ops.wm.read_factory_settings(use_empty=True)
def mat(name,col,m,r):
 a=b.data.materials.new(name); a.use_nodes=True
 a.diffuse_color=(*col,1);a.metallic=m;a.roughness=r
 p=a.node_tree.nodes.get('Principled BSDF')
 for k,v in [('Base Color',(*col,1)),('Metallic',m),('Roughness',r)]:p.inputs[k].default_value=v
 return a
steel=mat('Gunmetal',(.075,.071,.093),.85,.35)
gold=mat('AntiqueBrass',(.49,.245,.082),.84,.32)
edge=mat('HonedSilver',(.64,.63,.61),.92,.23)
hide=mat('Oxblood',(.055,.018,.018),0,.58)
black=mat('Patina',(.018,.011,.016),.65,.41)
def mesh(name,V,F,M,I=[]):
 d=b.data.meshes.new(name);d.from_pydata([Vector(v)*.01 for v in V],[],F);d.update()
 o=b.data.objects.new(name,d);b.context.collection.objects.link(o)
 for m in M:d.materials.append(m)
 for p,i in zip(d.polygons,I):p.material_index=i
 return o
def lathe(profile,m,z=0,side=0):
 V=[];F=[];n=32
 for j,(r,h) in enumerate(profile):
  for i in range(n):
   t=i*tau/n;x=r*cos(t);y=r*sin(t)
   V.append((x,-side*h,z+side*y) if side else (x,y,h+z))
   k=j*n+i;l=j*n+(i+1)%n
   if j:F.append((k-n,l-n,l,k))
 F.extend([tuple(reversed(range(n))),tuple(range(len(V)-n,len(V)))])
 mesh('Fitting',V,F,[m])
lathe([(1.5,-9),(1.75,-8),(1.55,0),(1.75,8),(1.5,12)],black)
for i in range(10):
 V=[];F=[]
 for j in range(49):
  t=tau*j/48;h=-9+i*1.7+1.7*j/48
  for dz,dr in [(0,0),(.12,.13),(1.53,.13),(1.67,0),(1.67,-.2),(0,-.2)]:
   r=1.59+.018*abs(h)+dr
   V.append((r*cos(t),r*sin(t),max(-8.1,min(8.1,h+dz))))
  if j:
   for k in range(6):
    a=j*6+k;c=j*6+(k+1)%6;F.append((a-6,a,c,c-6))
 F.extend([tuple(range(6)),tuple(reversed(range(288,294)))])
 mesh('Wrap',V,F,[hide])
for z in (-8,8):
 lathe([(1.7,-1),(2,-.85),(2,.85),(1.7,1)],gold,z)
 for h in [-.63,.63]:lathe([(2.01,h-.05),(2.01,h+.05)],black,z)
lathe([(1.35,-10),(1.8,-9.4),(1.8,-9)],steel)
b.ops.mesh.primitive_torus_add(major_radius=.018,minor_radius=.0033,location=(0,0,-.114),rotation=(pi/2,0,0))
b.context.object.data.materials.append(gold)
lathe([(1.8,9),(1.55,10),(2.25,12),(2.3,14)],gold)
for s in [-1,1]:
 for m,r,h in [(steel,3.8,1.45),(gold,3.45,1.65),(black,2.95,1.76),(gold,2.72,1.9),(steel,2.42,2),(gold,1.55,2.35)]:
  lathe([(r,0.01),(r,h-.15),(r-.16,h)],m,14,s)
V=[];F=[];I=[]
for j in range(65):
 u=j/64;t=.05+u*3.04
 x=-18+18*cos(t);z=14+15*sin(t)
 w=5.15*(1-u)**.74+.02;d=.94*(1-u)**.55+.012
 for off,h in [(1,-.55),(1,.55),(.91,1),(.79,1),(.77,.96),(-.32,.8),(-.95,.035),(-.95,-.035),(-.32,-.8),(.77,-.96),(.79,-1),(.91,-1)]:
  V.append((x+w*off*cos(t),d*h,z+w*off*sin(t)))
 if j:
  for k,m in enumerate([0,1,0,1,0,2,2,2,0,1,0,1]):
   a=j*12+k;c=j*12+(k+1)%12;F.append((a-12,c-12,c,a));I.append(m)
F.extend([tuple(reversed(range(12))),tuple(range(768,780))])
mesh('Crescent',V,F,[steel,gold,edge],I)
for s in [-1,1]:
 for x,z in [(1,18),(-1,21),(-4,24)]:
  b.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=.0038,location=(x*.01,s*.008,z*.01))
  b.context.object.data.materials.append(gold)
b.ops.object.select_all(action='SELECT');b.ops.object.join()
o=b.context.object;o.name='SM_HunterSickle'
b.ops.object.transform_apply(location=True,rotation=True,scale=True)
b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT');b.ops.mesh.normals_make_consistent(inside=False);b.ops.uv.smart_project(island_margin=.002);b.ops.object.mode_set(mode='OBJECT')
print('Weapon',o.dimensions,len(o.data.polygons))
b.ops.export_scene.fbx(filepath=str(out/'SM_HunterSickle.fbx'),use_selection=True,apply_scale_options='FBX_SCALE_UNITS')
b.ops.export_scene.gltf(filepath=str(out/'SM_HunterSickle.glb'),use_selection=True)
def render(mid,span,name):
 sc=b.context.scene;sc.world=b.data.worlds.new('Studio');sc.world.color=(.14,.15,.19)
 sc.render.engine='CYCLES';sc.cycles.samples=5;sc.render.resolution_x=sc.render.resolution_y=720;sc.render.resolution_percentage=100
 for delta,p in [((-1,-2,2),105),((1,0,1),70),((0,-1,-1),38)]:
  b.ops.object.light_add(type='AREA',location=Vector(mid)+Vector(delta));l=b.context.object;l.data.energy=p;l.data.shape='DISK';l.data.size=1.5;l.rotation_euler=(-Vector(delta)).to_track_quat('-Z','Y').to_euler()
 b.ops.object.camera_add(location=Vector(mid)+Vector((.55,-3,.5)));cam=b.context.object;cam.rotation_euler=(Vector(mid)-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=span;sc.camera=cam
 sc.render.filepath=str(out/(name+'.png'));b.ops.wm.save_as_mainfile(filepath=str(out/(name+'.blend')));b.ops.render.render(write_still=True)
render((-.157,0,.09),.52,'Sickle')
