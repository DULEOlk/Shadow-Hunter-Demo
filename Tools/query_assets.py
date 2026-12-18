import unreal as u
ar=u.AssetRegistryHelpers.get_asset_registry()
for d in ar.get_assets_by_path('/Game/Hunter/Meshy',True):
 print(d.package_name,d.asset_name,d.asset_class_path)
