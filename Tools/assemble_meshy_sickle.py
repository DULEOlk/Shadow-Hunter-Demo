import bpy as b, bmesh, math
from mathutils import Matrix,Vector
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'美术素材'/'Hunter'
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.gltf(filepath=str(out/'Sickle_Meshy.glb'))
w=next(o for o in b.context.scene.objects if o.type=='MESH')
w.name='SM_HunterSickle'
w.data.transform(w.matrix_world)
w.matrix_world=Matrix.Identity(4)
bm=bmesh.new()
bm.from_mesh(w.data)
extra=[v for v in bm.verts if v.co.z<-.39 and v.co.x<.16]
print('REMOVED',len(extra))
bmesh.ops.delete(bm,geom=extra,context='VERTS')
bm.to_mesh(w.data)
bm.free()
w.data.transform(Matrix.Scale(.46,4)@Matrix.Translation((-.272,0,.187)))
mat=w.active_material
mat.name='SickleSteel'
for n in mat.node_tree.nodes:
    if n.type=='TEX_IMAGE':
        name={'Base Color':'Color','Color':'Normal' if n.outputs[0].links[0].to_node.type=='NORMAL_MAP' else 'ORM'}[n.outputs[0].links[0].to_socket.name]
        i=n.image
        print('MAP',i.name,name,i.file_format)
        i.save(filepath=str(out/('T_Sickle_'+name+'.png'))) if i.file_format=='PNG' else None
        if i.file_format!='PNG':
            i.file_format='PNG'
            i.save(filepath=str(out/('T_Sickle_'+name+'.png')))
        i.pack()
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=8
s.cycles.use_denoising=True
s.world=b.data.worlds.new('Studio')
s.world.color=(.21,.22,.25)
s.render.resolution_percentage=100
b.context.preferences.filepaths.save_version=0
def studio(mid,size):
    for pos,power in [((-2,-3,4),400),((3,-2,2),180),((1,2,3),470),((0,-3,-1),65)]:
        b.ops.object.light_add(type='AREA',location=Vector(mid)+Vector(pos))
        l=b.context.object
        l.data.energy=power
        l.data.size=3
        l.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    b.ops.object.camera_add(location=Vector(mid)+Vector((0,-5,0)),rotation=(math.pi/2,0,0))
    s.camera=b.context.object
    s.camera.data.type='ORTHO'
    s.camera.data.ortho_scale=size
def render(name,x,y):
    s.render.resolution_x=x
    s.render.resolution_y=y
    s.render.filepath=str(out/(name+'.png'))
    b.ops.object.select_all(action='DESELECT')
    w.select_set(True)
    b.context.view_layer.objects.active=w
    for a in b.context.screen.areas:
        if a.type=='VIEW_3D':
            v=a.spaces.active
            v.region_3d.view_distance=s.camera.data.ortho_scale*1.35
            v.region_3d.view_location=(s.camera.location.x,0,s.camera.location.z)
            v.region_3d.view_rotation=(.707107,.707107,0,0)
            v.shading.color_type='TEXTURE'
            v.overlay.show_overlays=False
    b.ops.wm.save_as_mainfile(filepath=str(out/(name+'.blend')))
    b.ops.render.render(write_still=True)
print('BLADE',len(w.data.polygons),w.dimensions[:])
b.ops.export_scene.fbx(filepath=str(out/'SM_HunterSickle.fbx'),use_selection=True,apply_scale_options='FBX_SCALE_NONE',mesh_smooth_type='FACE')
b.ops.export_scene.gltf(filepath=str(out/'SM_HunterSickle.glb'),use_selection=True)
studio((-.125,0,.086),.52)
render('Sickle',700,700)
with b.data.libraries.load(str(out/'Hunter_Meshy.blend')) as (src,dst):
    dst.objects=src.objects
h=next(o for o in dst.objects if o.type=='MESH')
s.collection.objects.link(h)
b.context.view_layer.update()
h.data.transform(h.matrix_world)
h.matrix_world=Matrix.Identity(4)
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from hunter_grip import pose
pose(h,w)
for o in list(s.objects):
    if o.type in ('LIGHT','CAMERA'):b.data.objects.remove(o,do_unlink=True)
studio((.14,0,.95),2.06)
render('Hunter_With_Sickle',920,1150)
