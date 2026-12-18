import bpy as b, math
from pathlib import Path
root=Path(__file__).resolve().parents[1]
for name in ['Walk','Run','Stop','Idle','Jump','Fall','Land']:
    b.ops.wm.read_factory_settings(use_empty=True)
    custom=name in ['Idle','Jump','Fall','Land']
    source='walk' if custom else name.lower()
    b.ops.import_scene.fbx(filepath=str(root/'美术素材/Hunter'/('Meshy_'+source+'.fbx')))
    if name=='Walk':
        import sys
        sys.path.insert(0,str(root/'Tools'))
        from hunter_grip import pose
        from types import SimpleNamespace
        from mathutils import Matrix
        mesh=next(o for o in b.context.scene.objects if o.type=='MESH')
        to_world=Matrix.Scale(1.895,4)@mesh.matrix_world
        mesh.data.transform(to_world)
        # Keep the palm rigid against the handle and blend into the sleeve.
        for side,sign in [('Left',1),('Right',-1)]:
            hand=mesh.vertex_groups['mixamorig:'+side+'Hand']
            arm=mesh.vertex_groups['mixamorig:'+side+'ForeArm']
            for vertex in mesh.data.vertices:
                x,y,z=vertex.co*100
                if sign*x<39 or not 79<z<113:
                    continue
                weight=max(0,min(1,(113-z)/10))
                weight=weight*weight*(3-2*weight)
                for group in list(vertex.groups):
                    mesh.vertex_groups[group.group].remove([vertex.index])
                hand.add([vertex.index],weight,'REPLACE')
                arm.add([vertex.index],1-weight,'REPLACE')
                if side=='Right' and z<99:
                    # Resolve finger spread across the knuckles separately from palm flexion.
                    spread=-.64*(x+54)+.77*(y+11)
                    close=min(1,(99-z)/10)
                    close*=close*(3-2*close)
                    if spread < -8:
                        # Oppose the thumb toward the index finger.
                        vertex.co.x-=.035*close
                        vertex.co.y+=.023*close
                        continue
                    curl=max(0,(96-z)/12)
                    inward=(6.8+.21*spread)*curl**1.65
                    gather=-.49*spread*close
                    vertex.co.x+=(.77*inward-.64*gather)/100
                    vertex.co.y+=(.64*inward+.77*gather)/100
                    vertex.co.z+=.033*curl*curl
        pose(mesh,SimpleNamespace())
        mesh.data.transform(to_world.inverted())
        mesh.data.update()
    scene=b.context.scene
    rig=next(o for o in scene.objects if o.type=='ARMATURE')
    names=dict(Hips='pelvis',Spine='spine_01',Spine1='spine_02',Spine2='spine_03',Neck='neck_01',Head='head')
    for side,suffix in [('Left','_l'),('Right','_r')]:
        for key,value in zip(['Arm','ForeArm','Hand','UpLeg','Leg','Foot','ToeBase'],['upperarm','lowerarm','hand','thigh','calf','foot','ball']):
            names[side+key]=value+suffix
    for bone in rig.data.bones:
        key=bone.name.split(':')[-1]
        bone.name=names.get(key,key)
    rig.name='HunterRoot'
    scene.frame_start=13 if name=='Stop' else 1
    scene.frame_end=dict(Walk=126,Run=22,Stop=38,Idle=91,Jump=13,Fall=16,Land=10)[name]
    bones=rig.pose.bones
    if custom:
        rig.animation_data_clear()
        for p in bones:p.matrix_basis.identity()
    for frame in range(scene.frame_start,scene.frame_end+1):
        scene.frame_set(frame)
        hip=bones['pelvis']
        if name=='Stop':
            hip.location.z=0
            hip.keyframe_insert('location',index=2)
        if custom:
            t=(frame-1)/(scene.frame_end-1)
            breath=math.sin(2*math.pi*t)
            lift=dict(Idle=0,Jump=t,Fall=1-.35*t,Land=0)[name]
            squat=math.sin(math.pi*t) if name=='Land' else 0
            hip.location.y=.004*breath-.056*squat
            hip.keyframe_insert('location')
            def turn(key,axis,angle):
                p=bones[key]
                p.rotation_mode='XYZ'
                p.rotation_euler=p.bone.matrix_local.to_3x3().transposed()@__import__('mathutils').Vector(axis)*angle
                p.keyframe_insert('rotation_euler')
            turn('spine_02',(1,0,0),-.018+.018*breath-.24*squat)
            for side,sign in [('l',1),('r',-1)]:
                turn('upperarm_'+side,(0,0,1),sign*(.24-.18*lift+.012*breath))
                turn('lowerarm_'+side,(1,0,0),-.27-.4*lift)
                turn('thigh_'+side,(1,0,0),-.08-.5*squat-(.85 if sign==1 else .28)*lift)
                turn('calf_'+side,(1,0,0),.16+1.0*squat+.87*lift)
                turn('foot_'+side,(1,0,0),-.08-.5*squat)
    b.ops.object.select_all(action='SELECT')
    b.ops.export_scene.fbx(filepath=str(root/'Saved'/('Hunter'+name+'.fbx')),object_types={'ARMATURE','MESH'} if name=='Walk' else {'ARMATURE'},add_leaf_bones=False,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,global_scale=1.88,apply_scale_options='FBX_SCALE_NONE')

