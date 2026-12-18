import unreal as u
from pathlib import Path
t=u.AssetExportTask()
t.object=u.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple')
t.filename=str(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'MannyRef.fbx')
t.automated=True
t.prompt=False
t.replace_identical=True
t.options=u.FbxExportOption()
t.options.set_editor_property('level_of_detail',False)
print('REF_EXPORT',u.Exporter.run_asset_export_task(t))
