import unreal as u
from pathlib import Path
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest = '/Game/Hunter/PlayableCM'
skel = u.load_asset(dest+'/HunterBody').get_editor_property('skeleton')
for i,frames in enumerate([32,20,52],1):
    name = f'HunterAttack_0{i}'
    o = u.FbxImportUI()
    o.automated_import_should_detect_type = False
    o.import_as_skeletal = True
    o.import_mesh = False
    o.import_animations = True
    o.import_materials = o.import_textures = o.create_physics_asset = False
    o.mesh_type_to_import = u.FBXImportType.FBXIT_ANIMATION
    o.skeleton = skel
    task = u.AssetImportTask()
    task.filename = str(root/'Saved'/(name+'.fbx'))
    task.destination_path = dest
    task.destination_name = name
    task.automated = task.replace_existing = True
    task.options = o
    task.factory = u.FbxFactory()
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    clip, = task.get_objects()
    assert isinstance(clip,u.AnimSequence) and clip.get_editor_property('skeleton') == skel
    assert abs(clip.get_play_length()*30-frames)<0.1, clip.get_play_length()
    assert u.EditorAssetLibrary.save_loaded_asset(clip,False)
    u.log_warning(f'STRIKE {clip.get_path_name()} {clip.get_play_length()} {skel.get_path_name()}')
