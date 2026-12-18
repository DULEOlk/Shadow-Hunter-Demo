import bpy,sys
from mathutils import Matrix
args=sys.argv[sys.argv.index('--')+1:]; target,source,out=args
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=target,use_anim=False)
target_arm=[o for o in bpy.context.scene.objects if o.type=='ARMATURE'][0]; target_arm.name='HunterTarget'
# hide target mesh objects
for o in bpy.context.scene.objects:
 if o.type=='MESH': o.hide_render=True
bpy.ops.import_scene.fbx(filepath=source,use_anim=True)
source_arm=[o for o in bpy.context.scene.objects if o.type=='ARMATURE' and o!=target_arm][0]; source_arm.name='MeshySource'
source_action=source_arm.animation_data.action
# standard mapping
mp={'mixamorig:Hips':'pelvis','mixamorig:Spine':'spine_01','mixamorig:Spine1':'spine_02','mixamorig:Spine2':'spine_03','mixamorig:Neck':'neck_01','mixamorig:Head':'head','mixamorig:LeftShoulder':'clavicle_l','mixamorig:LeftArm':'upperarm_l','mixamorig:LeftForeArm':'lowerarm_l','mixamorig:LeftHand':'hand_l','mixamorig:RightShoulder':'clavicle_r','mixamorig:RightArm':'upperarm_r','mixamorig:RightForeArm':'lowerarm_r','mixamorig:RightHand':'hand_r','mixamorig:LeftUpLeg':'thigh_l','mixamorig:LeftLeg':'calf_l','mixamorig:LeftFoot':'foot_l','mixamorig:RightUpLeg':'thigh_r','mixamorig:RightLeg':'calf_r','mixamorig:RightFoot':'foot_r'}
# constraints on target bones copy source local transforms
bpy.context.view_layer.objects.active=target_arm; target_arm.select_set(True)
for sb,tb in mp.items():
 if sb not in source_arm.pose.bones or tb not in target_arm.pose.bones: continue
 c=target_arm.pose.bones[tb].constraints.new('COPY_TRANSFORMS'); c.name='MeshyRetarget'; c.target=source_arm; c.subtarget=sb; c.target_space='POSE'; c.owner_space='POSE'; c.influence=1
# bake target
bpy.context.view_layer.objects.active=target_arm; target_arm.select_set(True); source_arm.select_set(False)
scene=bpy.context.scene; scene.frame_start=1; scene.frame_end=int(source_action.frame_range[1]); scene.frame_set(1)
bpy.ops.nla.bake(frame_start=1,frame_end=scene.frame_end,step=1, only_selected=False,visual_keying=True,clear_constraints=True,use_current_action=True,clean_curves=False)
# export target armature + mesh, baked action
for o in bpy.context.scene.objects: o.select_set(o==target_arm or o.type=='MESH' and o.name.startswith('SK_Hunter'))
bpy.context.view_layer.objects.active=target_arm
bpy.ops.export_scene.fbx(filepath=out, use_selection=True, bake_anim=True, bake_anim_use_all_actions=False, add_leaf_bones=False, primary_bone_axis='Y', secondary_bone_axis='X', apply_scale_options='FBX_SCALE_ALL')
print('EXPORTED',out,'frames',scene.frame_end)
