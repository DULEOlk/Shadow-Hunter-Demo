import unreal
for p in ['/Game/Hunter/PlayableCM/HunterBody.HunterBody','/Game/Hunter/MeshyGenerated/AnimRig/TripleComboRig.TripleComboRig']:
 m=unreal.load_asset(p); rs=m.get_editor_property('ref_skeleton'); print('MESH',p,'bones',rs.get_num()); print([str(rs.get_bone_name(i)) for i in range(rs.get_num())])
