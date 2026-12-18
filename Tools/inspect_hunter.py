import unreal as u
sk=u.load_asset('/Game/Hunter/SK_Hunter')
print('SK',sk.get_bounds(),len(sk.materials))
for i,m in enumerate(sk.materials):
    print('MAT',i,str(m.material_interface) if m.material_interface else 'NONE')
sm=u.load_asset('/Game/Hunter/SM_HunterSickle')
print('SM',sm.get_bounds(),len(sm.static_materials))
for i,m in enumerate(sm.static_materials):
    print('SMMAT',i,m.material_interface.get_path_name() if m.material_interface else 'NONE')
