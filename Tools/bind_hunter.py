import bpy as b
from pathlib import Path
from mathutils import Vector
base=Path(__file__).resolve().parents[1]
out=base/'美术素材'/'Hunter'
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.fbx(filepath=str(base/'Saved/MannyRef.fbx'),use_prepost_rot=True)
rig=next(o for o in b.context.scene.objects if o.type=='ARMATURE')
print(rig.name,rig.matrix_world)
for bone in rig.data.bones:
 if not bone.name.endswith('_r') and not 'twist' in bone.name:
  print(bone.name,tuple(round(x*100,1) for x in rig.matrix_world @ bone.head_local))
for obj in list(b.context.scene.objects):
 if obj!=rig:b.data.objects.remove(obj,do_unlink=True)
rig.scale=(1,1,1)
b.context.scene.unit_settings.scale_length=.01
with b.data.libraries.load(str(out/'Hunter_A_Prototype.blend')) as (a,d):
 d.objects=['Hunter_A_Prototype']
o=d.objects[0];b.context.collection.objects.link(o)
o.name='SK_Hunter'
o.parent=rig
o.modifiers.new('Skin','ARMATURE').object=rig
groups={j.name:o.vertex_groups.new(name=j.name) for j in rig.data.bones}
def sat(x):return max(0,min(1,x))
def ramp(z,levels):
 for (a,x),(c,y) in zip(levels,levels[1:]):
  if z<=c:
   f=sat((z-a)/(c-a));return {x:1-f,y:f}
 return {levels[-1][1]:1}
M=o.data
adj=[set() for v in M.vertices]
for e in M.edges:
 i,j=e.vertices;adj[i].add(j);adj[j].add(i)
todo=set(range(len(adj)))
while todo:
 ids=set();stack=[todo.pop()]
 while stack:
  i=stack.pop();ids.add(i)
  for j in adj[i]&todo:todo.remove(j);stack.append(j)
 pts=[M.vertices[i].co*100 for i in ids]
 cx,cy,cz=sum(pts,Vector())/len(pts)
 low=min(p.z for p in pts);high=max(p.z for p in pts)
 skirt=low<38 and high>135
 sleeve=abs(cx)>22 and low>70
 for i in ids:
  v=M.vertices[i];p=v.co*100;x,y,z=p;side='_l' if x>0 else '_r';s=1 if x>0 else -1
  if sleeve:
   # Follow the flexed forearm and close the gap to the palm.
   k=sat((121-z)/29);h=sat((95-z)/8)
   p.x-=s*(7*k+1*h)
   p.y+=2-14*k-4*h
   p.z+=12*k
   if z<92:
    p.x-=s*(abs(x)-57)*.34
   w=ramp(z,[(87,'hand'+side),(97,'lowerarm'+side),(114,'lowerarm'+side),(128,'upperarm'+side),(145,'upperarm'+side),(154,'clavicle'+side)])
  elif skirt and z<98:
   f=sat((97-z)/59)*(.55-.21*sat(y/25))
   l=sat(.5+x/31)
   w={'pelvis':1-f,'thigh_l':l*f,'thigh_r':(1-l)*f}
  elif high<96:
   w=ramp(z,[(5,'foot'+side),(14,'calf'+side),(44,'calf'+side),(57,'thigh'+side),(78,'thigh'+side),(94,'pelvis')])
  elif high>=160:
   w={'head':1}
  else:
   w=ramp(z,[(96,'pelvis'),(103,'spine_01'),(110,'spine_02'),(117,'spine_03'),(127,'spine_04'),(143,'spine_05')])
   if abs(x)>17 and z>125 and low>=125:
    a=sat((abs(x)-17)/14)*.65
    w={k:r*(1-a) for k,r in w.items()};w['upperarm'+side]=a
  v.co=p
  for name,val in w.items():
   if val>.0001:groups[name].add([i],val,'REPLACE')
b.ops.object.select_all(action='DESELECT')
for a in [o,rig]:a.select_set(True)
b.context.view_layer.objects.active=rig
b.context.view_layer.update()
print('BOUND',o.dimensions,len(groups))
b.ops.wm.save_as_mainfile(filepath=str(out/'Hunter_Rig.blend'))
b.ops.export_scene.fbx(filepath=str(out/'SK_Hunter.fbx'),use_selection=True,add_leaf_bones=False,bake_anim=False,axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
