import unreal as u
from pathlib import Path

base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'美术素材'/'Hunter'
dest='/Game/Hunter/Meshy'
assets=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary

def import_task(filename,name,first=False,skeleton=None):
    task=u.AssetImportTask()
    task.filename=str(base/filename)
    task.destination_path=dest
    task.destination_name=name
    task.automated=True
    task.replace_existing=True
    task.save=True
    options=u.FbxImportUI()
    options.automated_import_should_detect_type=False
    options.import_mesh=first
    options.import_as_skeletal=True
    options.import_animations=True
    options.import_materials=False
    options.import_textures=False
    options.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
    options.create_physics_asset=first
    options.skeleton=skeleton
    task.options=options
    task.factory=u.FbxFactory()
    assets.import_asset_tasks([task])
    print('IMPORTED',name,task.imported_object_paths)
    return task.get_objects()

walk=import_task('Meshy_walk.fbx','SK_Hunter_Meshy_Walk',True)
skel=next((o for o in walk if isinstance(o,u.SkeletalMesh)),None)
if not skel:
    raise RuntimeError('Meshy walk skeletal mesh was not imported')
skeleton=skel.get_editor_property('skeleton')
print('SKELETON',skeleton.get_path_name())
run=import_task('Meshy_run.fbx','Meshy_Run',False,skeleton)
stop=import_task('Meshy_stop.fbx','Meshy_Stop',False,skeleton)
for obj in [skel,skeleton]+list(run)+list(stop):
    if obj and hasattr(obj,'get_path_name'):
        lib.save_loaded_asset(obj,False)
print('MESHY_MOTION_IMPORT_OK',skeleton.get_path_name())
