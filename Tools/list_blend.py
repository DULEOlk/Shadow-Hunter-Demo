import bpy
p=r'F:\\Epic Games\\Unreal Projects\\Demo_005\\美术素材\\Hunter\\Hunter_Meshy.blend'
bpy.ops.wm.open_mainfile(filepath=p)
print('objects',[(o.name,o.type) for o in bpy.data.objects])
print('images',[(i.name,i.filepath,i.size[:]) for i in bpy.data.images])
for m in bpy.data.materials:
 print('MAT',m.name, m.use_nodes)
 if m.use_nodes:
  for n in m.node_tree.nodes:
   if n.type=='TEX_IMAGE': print('IMGNODE',n.name,n.image.name if n.image else None)
