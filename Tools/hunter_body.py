from pathlib import Path
src=Path(__file__).with_name('hunter_sickle.py').read_text(encoding='utf-8-sig')
exec(src[:src.index('def lathe')])
exec(src[src.index('def render'):src.index('render((-.157')])
coat=mat('Charcoal',(.019,.016,.024),.09,.53)
trim=mat('Lapel',(.043,.037,.047),.15,.42)
red=mat('Wine',(.17,.018,.042),.12,.4)
void=mat('Void',(.004,.002,.007),0,.83)
tar=mat('Shadow',(.018,.005,.032),.42,.22)
violet=mat('Veins',(.38,.035,.65),.35,.28)
def ball(x,y,z,a,c,d,m):
 b.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=12,location=(x*.01,y*.01,z*.01))
 o=b.context.object;o.scale=(a*.01,c*.01,d*.01);o.data.materials.append(m)
def tube(P,r,m):
 c=b.data.curves.new('Seam','CURVE');c.dimensions='3D';c.bevel_depth=r*.01;c.bevel_resolution=2;c.use_fill_caps=True
 s=c.splines.new('POLY');s.points.add(len(P)-1)
 for p,v in zip(s.points,P):p.co=(*[i*.01 for i in v],1)
 o=b.data.objects.new('Seam',c);b.context.collection.objects.link(o);c.materials.append(m)
def loft(m,rows,gap=False,fold=0):
 V=[];F=[];n=96
 for j,row in enumerate(rows):
  z,x,y,a,d,*extra=row;g=extra[0] if extra else 0
  for i in range(n+1):
   t=g+(tau-2*g)*i/n;w=fold*(.62*cos(12*t+.17*j)+.38*sin(7*t))*(1-j/len(rows))
   hem=(4*cos(2*t)+2.2*sin(5*t)-4*cos(t)) if gap and z==29 else (3*cos(2*t+.5)-2*cos(t) if gap and z==130 else 0)
   V.append((x+(a+w)*sin(t),y-(d+w)*cos(t),z+hem))
   k=len(V)-1
   if i*j:F.append((k-n-2,k-n-1,k,k-1))
 if not gap:F.extend([tuple(reversed(range(n))),tuple(range(len(V)-n-1,len(V)-1))])
 o=mesh('Tailoring',V,F,[m])
 if gap:
  o.data.materials.append(red)
  mod=o.modifiers.new('Lining','SOLIDIFY');mod.thickness=.006;mod.material_offset=1
def panel(P,m):
 o=mesh('Panel',P,[tuple(range(len(P)))],[m]);o.modifiers.new('Edge','SOLIDIFY').thickness=.005
for s in [-1,1]:
 loft(black,[(6,s*15,0,5,6),(30,s*14,0,5.4,6),(46,s*13,-1,6,7),(52,s*12,0,6.6,7),(75,s*10,0,8.2,9),(93,s*8,0,8.8,10)])
 ball(s*15,-5,5,6,14,4.8,black);ball(s*15,-5,2,6.3,14.5,2,void)
 loft(hide,[(5,s*15,0,5.9,8),(13,s*15,0,5.6,6.7),(23,s*14,0,6.3,7),(24,s*14,0,6.8,7.5)])
 for z in [10,13,16,19]:tube([(s*15-3,-6,z),(s*15+3,-6,z+1)],.34,trim)
 loft(coat,[(111,s*43,-2,4.8,5),(122,s*35,-1,5.5,6),(131,s*29,0,6,6.5),(144,s*22,0,7,8),(149,s*18,0,5,6)])
 M=tar if s<0 else black
 loft(M,[(91,s*56,-4,3.3,3),(96,s*53,-3,4,4),(110,s*44,-2,5,5.5),(115,s*40,-2,4,4)])
 loft(trim,[(109,s*45,-2,5.7,6),(114,s*41,-2,5.7,6)])
 ball(s*58,-4,88,4.5,2.9,6,M)
 for i in range(4):
  u=i-1.5;tube([(s*(58+u*1.85),-4,86),(s*(60+u*2.1),-4.7,81),(s*(61+u*2.35),-5.6,77+abs(u)*1.7)],.85,M)
 tube([(s*55,-5,89),(s*52,-6,85),(s*51,-6,82)],1.15,M)
 if s<0:
  for i in range(3):tube([(-47+i,-7.15,108),(-50+i,-7.2,102),(-50+i,-7.16,100),(-55+i,-6.28,94),(-58+i,-6.85,88)],.19,violet)
loft(trim,[(83,0,0,17,11),(105,0,0,14,10),(134,0,0,19,12),(146,0,0,21,10),(153,0,0,7,7)])
loft(coat,[(29,0,8,34,29,.82),(39,0,6,32,27,.78),(56,0,4,28,23,.71),(73,0,2,24,18,.61),(90,0,0,20,14,.44),(106,0,0,15.4,11,.12),(134,0,0,20,13,.56),(148,0,0,22,11,.55),(152,0,0,9,8,.53)],True,1.35)
loft(black,[(101,0,0,17,12.6),(107,0,0,16.8,12.6)])
tube([(-4,-13,101),(4,-13,101),(4,-13,107),(-4,-13,107),(-4,-13,101)],.62,gold)
for s in [-1,1]:
 panel([(s*3,-12,111),(s*18,-10,140),(s*13,-11,141),(s*17,-10,145),(s*6,-11,151)],trim)
 for z in [113,120,127]:ball(s*3,-12.4,z,.75,.65,.75,gold)
tube([(3+10*i/24,-13+3*(i/24)**2,121-5*sin(pi*i/24)) for i in range(25)],.23,gold)
panel([(-2,-12,146),(0,-13,131),(2,-12,146)],red)
ball(0,-12,147,2.6,1,2,red)
loft(coat,[(130,0,0,34,18,.57),(140,0,0,31,16.8,.62),(145,0,0,29,15,.65),(150,0,0,24,12,.58),(154,0,0,11,9,.58)],True,.72)
loft(trim,[(147,0,0,11,10,.75),(158,0,0,15,12,.91)],True)
ball(0,-1,161,8.8,9,12,void)
loft(coat,[(169,0,-1,19,17),(170,0,-1,19.5,17.4),(170.5,0,-1,10.3,11),(180,0,-1,9,9.6),(181,0,-1,8,8.6)])
loft(black,[(171,0,-1,10.6,11.2),(174,0,-1,10.2,10.9)])
ball(8,-8,172.5,1,1,1.5,gold)
# Shoulder mantle piping, back storm strap, belt keepers and a brass hat clasp
for s in [-1,1]:
 tube([(s*5,11,150),(s*12,15.6,141),(s*17,16.6,132)],.39,black)
 ball(s*14,15.6,137,1.05,.72,1.05,gold)
 ball(s*10,11,104,1.4,1.3,4.2,hide)
 tube([(s*10,11,105),(s*4,13,103),(0,13.3,103)],.65,hide)
tube([(0,14,106),(0,14,100)],.48,gold)
loft(trim,[(131,0,0,34.5,18.45,.57),(132.3,0,0,34.4,18.4,.57)],True,.4)
loft(hide,[(172,0,-1,10.75,11.4),(172.6,0,-1,10.7,11.4)])
b.ops.object.select_all(action='SELECT');b.context.view_layer.objects.active=b.context.selected_objects[0]
b.ops.object.convert(target='MESH');b.ops.object.join();o=b.context.object;o.name='Hunter_A_Prototype'
b.ops.object.transform_apply(location=True,rotation=True,scale=True)
b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT');b.ops.mesh.remove_doubles(threshold=.00001);b.ops.mesh.normals_make_consistent(inside=False);b.ops.uv.smart_project(island_margin=.002);b.ops.object.mode_set(mode='OBJECT')
b.ops.object.shade_smooth_by_angle()
print(o.dimensions,len(o.data.polygons))
b.ops.export_scene.fbx(filepath=str(out/'Hunter_A_Prototype.fbx'),use_selection=True,apply_scale_options='FBX_SCALE_UNITS')
b.ops.export_scene.gltf(filepath=str(out/'Hunter_A_Prototype.glb'),use_selection=True)
render((0,0,.91),2.04,'Hunter_A_Prototype')

for name in ['SM_HunterSickle','Hunter_A_Prototype']:
 b.ops.wm.read_factory_settings(use_empty=True)
 b.ops.import_scene.fbx(filepath=str(out/(name+'.fbx')))
 obj=next(x for x in b.context.scene.objects if x.type=='MESH')
 print(name,obj.dimensions,obj.location,len(obj.data.uv_layers),len(obj.data.materials))
