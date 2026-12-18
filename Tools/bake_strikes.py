from pathlib import Path
import bpy as b
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.fbx(filepath=str(root/'美术素材/Hunter/Meshy_left_sickle_three_stage.fbx'))
scene = b.context.scene
rig = next(o for o in scene.objects if o.type == 'ARMATURE')
names=dict(Hips='pelvis',Spine='spine_01',Spine1='spine_02',Spine2='spine_03',Neck='neck_01',Head='head')
for side,suffix in [('Left','_l'),('Right','_r')]:
    for key,value in zip(['Arm','ForeArm','Hand','UpLeg','Leg','Foot','ToeBase'],['upperarm','lowerarm','hand','thigh','calf','foot','ball']):
        names[side+key]=value+suffix
for bone in rig.data.bones:
    key=bone.name.split(':')[-1]
    bone.name=names.get(key,key)
rig.name='HunterRoot'
hip = rig.pose.bones['pelvis']
# Retain vertical weight shifts. The character capsule owns planar travel.
positions = []
for f in range(1,136):
    scene.frame_set(f)
    positions.append(hip.location.copy())
vertical = (rig.matrix_world @ hip.bone.matrix_local).to_3x3().inverted() @ Vector((0,0,1))
vertical.normalize()
for frame, pos in enumerate(positions,1):
    hip.location = vertical * vertical.dot(pos)
    hip.keyframe_insert('location',frame=frame)
for n,(start,end) in enumerate([(9,41),(41,61),(61,113)],1):
    scene.frame_start, scene.frame_end = start,end
    scene.frame_set(start)
    b.ops.export_scene.fbx(filepath=str(root/'Saved'/f'HunterAttack_0{n}.fbx'),
        object_types={'ARMATURE'},add_leaf_bones=False,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,global_scale=1.88,
        apply_scale_options='FBX_SCALE_NONE')
