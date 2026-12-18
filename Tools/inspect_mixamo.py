import bpy
from pathlib import Path
import json
clips={}
reference=None
for p in (Path(__file__).resolve().parents[1]/"美术素材"/"Mixamo").glob("*.fbx"):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(p))
    rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    a,b=map(int,rig.animation_data.action.frame_range)
    tree={(i.name,i.parent.name if i.parent else None) for i in rig.data.bones}
    if reference is None:
        reference=tree
    print(p.name,len(tree),a,b,'same hierarchy',tree==reference)
    hips=next(i for i in rig.pose.bones if i.name.endswith('Hips'))
    bones=list(rig.pose.bones)
    frames=[]
    for f in range(a,b+1):
        bpy.context.scene.frame_set(f)
        frames.append([[round(c,4) for c in rig.matrix_world @ i.head] for i in bones])
    clips[p.stem]=dict(names=[i.name.split(':')[-1] for i in bones],
                       parents=[bones.index(i.parent) if i.parent else -1 for i in bones],frames=frames)
    for side in ('LeftHand','RightHand','LeftFoot','RightFoot','Hips'):
        bone=next(i for i in rig.pose.bones if i.name.endswith(side))
        points=[]
        for f in range(a,b+1):
            bpy.context.scene.frame_set(f)
            pos=rig.matrix_world @ bone.head
            if side!='Hips':
                pos-=rig.matrix_world @ hips.head
            points.append(pos)
        steps=[(x-y).length for x,y in zip(points,points[1:])]
        print(side,round(sum(steps),3),'peak',a+1+steps.index(max(steps)),
              'range',tuple(round(max(v[k] for v in points)-min(v[k] for v in points),2) for k in range(3)),
              'meanZ',round(sum(v.z for v in points)/len(points),2))
if clips:
    template=Path(__file__).with_name('mixamo_preview.html').read_text(encoding='utf8')
    (p.parent/'动作预览.html').write_text(template.replace('/*DATA*/{}',json.dumps(clips)),encoding='utf8')
    print(clips[p.stem]['names'])
