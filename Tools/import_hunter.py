import unreal as u
from pathlib import Path
base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'美术素材'/'Hunter'
for name,sk in [('SM_HunterSickle',False),('SK_Hunter',True)]:
 t=u.AssetImportTask()
 t.filename=str(base/(name+'.fbx'))
 t.destination_path='/Game/Hunter'
 t.destination_name=name
 t.automated=True
 t.replace_existing=True
 t.replace_existing_settings=True
 t.save=True
 o=u.FbxImportUI()
 o.automated_import_should_detect_type=False
 o.import_mesh=True
 o.import_as_skeletal=sk
 o.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if sk else u.FBXImportType.FBXIT_STATIC_MESH
 o.import_materials=True
 o.import_textures=False
 o.import_animations=False
 if sk:
  o.skeleton=u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
  o.create_physics_asset=False
 else:
  o.static_mesh_import_data.combine_meshes=True
  o.static_mesh_import_data.auto_generate_collision=False
 t.options=o
 t.factory=u.FbxFactory()
 u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
 for m in t.get_objects():
  print('HUNTER_IMPORT',m.get_path_name(),[str(a.material_slot_name) for a in m.materials] if sk else [str(a.material_slot_name) for a in m.static_materials])
  if sk:print('HUNTER_SKELETON',m.skeleton.get_path_name(),m.get_bounds())
