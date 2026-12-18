import bpy as b
from math import pi
from pathlib import Path

root = Path(__file__).resolve().parents[1]
out = root / '美术素材' / 'Hunter'
b.ops.wm.open_mainfile(filepath=str(out / 'Hunter_A_Prototype.blend'))
with b.data.libraries.load(str(out / 'Sickle.blend')) as (src, dst):
    dst.objects = ['SM_HunterSickle']
weapon = dst.objects[0]
b.context.collection.objects.link(weapon)
weapon.location = (0.36, -0.08, 0.74)
weapon.rotation_euler[2] = pi
b.context.scene.render.filepath = str(out / 'Hunter_With_Sickle.png')
b.ops.wm.save_as_mainfile(filepath=str(out / 'Hunter_With_Sickle.blend'))
b.ops.render.render(write_still=True)
print('HUNTER_WITH_SICKLE', weapon.dimensions[:])
