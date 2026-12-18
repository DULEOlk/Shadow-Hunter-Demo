import unreal
p='/Game/Hunter/MeshyGenerated/AnimRig/TripleComboRig_Anim.TripleComboRig_Anim'
a=unreal.load_asset(p)
print('ASSET',a)
if a:
 print('LEN',a.get_editor_property('sequence_length'))
 print('RATE',a.get_editor_property('rate_scale'))
 print('SKELETON',a.get_editor_property('skeleton'))
