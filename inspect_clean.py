import unreal
for p in unreal.EditorAssetLibrary.list_assets('/Game/Hunter/MeshyGenerated/AnimOnly',recursive=True,include_folder=False):
 d=unreal.EditorAssetLibrary.find_asset_data(p); print(p,d.asset_class_path.asset_name)
