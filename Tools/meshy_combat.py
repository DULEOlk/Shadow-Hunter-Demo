from pathlib import Path
import bpy as b
from mathutils import Vector
root=Path(r'F:\\Epic Games\\Unreal Projects\\Demo_005')
def load(action):
    b.ops.wm.read_factory_settings(use_empty=True)
    file=root/'美术素材/Hunter'/f'Meshy_{action}.fbx' if isinstance(action,int) else action
    b.ops.import_scene.fbx(filepath=str(file))
    global rig
    rig=next(o for o in b.data.objects if o.type=='ARMATURE')
def sample(t):
    b.context.scene.frame_set(int(t),subframe=t-int(t))
def point(key):
    v=rig.matrix_world@next(p for p in rig.pose.bones if p.name.endswith(key)).head
    return Vector((v.x,-v.y,v.z))
def direction(a,c):
    return (point(c)-point(a)).normalized()
def emit(row):
    return '{'+','.join('FVector(%.6f,%.6f,%.6f)'%tuple(v) for v in row)+'},'
lines=['// One Hand Club Combo, mirrored for the left hand.',
       'static const FVector SickleMotion[3][25][11]={']
load(root/'美术素材/Mixamo/One Hand Club Combo.fbx')
for start,hit,end in [(1,25,40),(40,55,70),(70,80,110)]:
    sample(start)
    origin=point('Hips')
    lines.append('{')
    for i in range(25):
        sample(start+(hit-start)*i/10 if i<=10 else hit+(end-hit)*(i-10)/14)
        row=[direction(side+a,side+c) for side in ('Right','Left') for a,c in [('Arm','ForeArm'),('ForeArm','Hand')]]
        row.extend([direction('Hips','Neck'),direction('LeftArm','RightArm')])
        row.extend(direction(side+a,side+c) for side in ('Right','Left') for a,c in [('UpLeg','Leg'),('Leg','Foot')])
        for v in row:v.x*=-1
        delta=(point('Hips')-origin)*100
        row.append(Vector((-delta.x,delta.y,point('Hips').z*100-83)))
        lines.append(emit(row))
    lines.append('},')
lines.append('};')
# Project the horizontal root path onto the attack heading; keep recovery in place.
import math
curves=['// Cumulative root travel, sampled at the same times as the poses.',
        'static constexpr float RootDistance[3][25]={']
for start,hit,end in [(1,25,40),(40,55,70),(70,80,110)]:
    samples=[]
    for i in range(25):
        sample(start+(hit-start)*i/10 if i<=10 else hit+(end-hit)*(i-10)/14)
        samples.append(point('Hips').xy)
    lengths=[0.]
    for i in range(1,25):
        lengths.append(lengths[-1]+((samples[i]-samples[i-1]).length if i<=14 else 0))
    curves.append('{'+','.join(f'{v/lengths[-1]:.6f}f' for v in lengths)+'},')
curves.append('};')
(root/'Source/Demo_005/RootDistance.inl').write_text('\n'.join(curves)+'\n')
lines.extend(['// Regular Jump: lift-off through landing, without root travel.','static const FVector JumpMotion[19][9]={'])
load(466)
for i in range(16,35):
    sample(i)
    row=[direction(side+a,side+c) for side in ('Left','Right') for a,c in [('UpLeg','Leg'),('Leg','Foot'),('Arm','ForeArm'),('ForeArm','Hand')]]
    row.append(direction('Hips','Neck'))
    lines.append(emit(row))
lines.append('};')
load(root/'美术素材/Mixamo/Sword And Shield 180 Turn.fbx')
lines.append('static const FVector TurnMotion[26][10]={')
for i in range(1,27):
    sample(i)
    row=[direction(side+a,side+c) for side in ('Right','Left') for a,c in [('UpLeg','Leg'),('Leg','Foot'),('Arm','ForeArm'),('ForeArm','Hand')]]
    row.append(direction('Hips','Neck'))
    angle=math.pi*min(1,max(0,(i-2)/19))
    for v in row:
        x,y=-v.x,v.y
        v.x=x*math.cos(angle)-y*math.sin(angle)
        v.y=x*math.sin(angle)+y*math.cos(angle)
    row.append(Vector((0,0,point('Hips').z*100-85)))
    lines.append(emit(row))
lines.append('};')
(root/'Source/Demo_005/SickleMotion.inl').write_text('\n'.join(lines)+'\n')
