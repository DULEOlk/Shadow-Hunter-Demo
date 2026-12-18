import unreal as u
sk=u.load_asset('/Game/Hunter/Meshy/SK_Hunter_Meshy')
print('BONES',[str(x) for x in sk.get_editor_property('skeleton').get_editor_property('reference_skeleton').get_bone_names()])
