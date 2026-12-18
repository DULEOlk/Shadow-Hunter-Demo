import unreal as u
from pathlib import Path

base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'美术素材'/'Hunter'
task=u.AssetImportTask()
task.filename=str(base/'SK_Hunter_Meshy.fbx')
task.destination_path='/Game/Hunter/Meshy'
task.destination_name='SK_Hunter_Meshy'
task.automated=True
task.replace_existing=True
task.save=True
options=u.FbxImportUI()
options.automated_import_should_detect_type=False
options.import_mesh=True
options.import_as_skeletal=True
options.import_animations=False
options.import_materials=True
options.import_textures=True
options.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
options.create_physics_asset=True
task.options=options
task.factory=u.FbxFactory()
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
print('CHARACTER_IMPORTED',task.imported_object_paths)
