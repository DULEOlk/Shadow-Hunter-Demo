import unreal
src='F:/Epic Games/Unreal Projects/Demo_005/美术素材/Hunter/Meshy_triple_combo.fbx'
t=unreal.AssetImportTask(); t.filename=src; t.destination_path='/Game/Hunter/MeshyGenerated/AnimRig'; t.destination_name='TripleComboRig'; t.automated=True; t.replace_existing=True; t.save=True
o=unreal.FbxImportUI(); o.import_mesh=True; o.import_as_skeletal=True; o.import_animations=True; o.import_materials=False; o.import_textures=False; o.skeleton=None; t.options=o
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); print('IMPORTED',t.imported_object_paths)
