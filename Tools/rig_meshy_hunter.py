import bpy as b
from pathlib import Path
from mathutils import Vector

base=Path(__file__).resolve().parents[1]
out=base/'美术素材'/'Hunter'
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.fbx(filepath=str(base/'Saved/MannyRef.fbx'),use_prepost_rot=True)
rig=next(o for o in b.context.scene.objects if o.type=='ARMATURE')
for o in list(b.context.scene.objects):
    if o!=rig:b.data.objects.remove(o,do_unlink=True)
b.ops.import_scene.gltf(filepath=str(out/'Hunter_Meshy.glb'))
mesh=next(o for o in b.context.scene.objects if o.type=='MESH')
mesh.name='SK_Hunter_Meshy'
mesh.scale=(189.5,189.5,189.5)
mesh.location=(0,0,95.0)
b.context.view_layer.update()
rig.select_set(True)
mesh.select_set(True)
b.context.view_layer.objects.active=rig
b.ops.object.parent_set(type='ARMATURE_AUTO')
mod=mesh.modifiers.get('Armature')
if mod:mod.show_viewport=True
b.ops.wm.save_as_mainfile(filepath=str(out/'Hunter_Meshy_Rigged.blend'))
b.ops.object.select_all(action='DESELECT')
mesh.select_set(True)
rig.select_set(True)
b.context.view_layer.objects.active=rig
b.ops.export_scene.fbx(filepath=str(out/'SK_Hunter_Meshy.fbx'),use_selection=True,add_leaf_bones=False,bake_anim=False,axis_forward='-Y',axis_up='Z')
print('RIGGED',mesh.name,'verts',len(mesh.data.vertices),'groups',len(mesh.vertex_groups),'height',mesh.dimensions.z)
