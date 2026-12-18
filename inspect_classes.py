import unreal
root='/Game/Hunter/MeshyGenerated/Animations'
for a in unreal.EditorAssetLibrary.list_assets(root,recursive=True,include_folder=False):
 print(a, unreal.EditorAssetLibrary.find_asset_data(a).asset_class_path.asset_name)
