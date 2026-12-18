import unreal
for p in ['/Game/Hunter/PlayableCM/HunterBody.HunterBody','/Game/Hunter/MeshyGenerated/AnimRig/TripleComboRig.TripleComboRig']:
 m=unreal.load_asset(p); sk=m.get_editor_property('skeleton'); rs=sk.get_editor_property('reference_skeleton'); print(p,rs.get_num()); print([rs.get_bone_name(i) for i in range(rs.get_num())])
