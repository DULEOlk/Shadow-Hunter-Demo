import unreal
root='/Game/Hunter/MeshyGenerated/Animations'
for a in unreal.EditorAssetLibrary.list_assets(root,recursive=True,include_folder=False):
 try:
  print('DELETE',a,unreal.EditorAssetLibrary.find_asset_data(a).asset_class_path.asset_name)
  unreal.EditorAssetLibrary.delete_asset(a)
 except Exception as e: print('ERR',e)
unreal.EditorAssetLibrary.save_directory(root)

def imp(src,name):
 t=unreal.AssetImportTask(); t.filename=src; t.destination_path='/Game/Hunter/MeshyGenerated/AnimOnly'; t.destination_name=name; t.automated=True; t.replace_existing=True; t.save=True
 o=unreal.FbxImportUI(); o.import_mesh=False; o.import_animations=True; o.import_materials=False; o.import_textures=False; o.import_as_skeletal=False; o.skeleton=unreal.load_asset('/Game/Hunter/PlayableCM/HunterBody_Skeleton.HunterBody_Skeleton'); t.options=o
 unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
 print('IMPORT',name,t.imported_object_paths)
imp('F:/Epic Games/Unreal Projects/Demo_005/美术素材/Hunter/Meshy_triple_combo.fbx','TripleComboAnim')
imp('F:/Epic Games/Unreal Projects/Demo_005/美术素材/Hunter/Meshy_jump_best.fbx','JumpBestAnim')
