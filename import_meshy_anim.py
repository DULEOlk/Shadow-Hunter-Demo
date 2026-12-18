import unreal

def import_anim(path, name):
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = '/Game/Hunter/MeshyGenerated/Animations'
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = unreal.FbxImportUI()
    task.options.import_mesh = False
    task.options.import_as_skeletal = True
    task.options.import_animations = True
    task.options.import_materials = False
    task.options.import_textures = False
    task.options.skeleton = unreal.load_asset('/Game/Hunter/PlayableCM/HunterBody_Skeleton.HunterBody_Skeleton')
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    print('IMPORTED', path, task.imported_object_paths)

base='F:/Epic Games/Unreal Projects/Demo_005/美术素材/Hunter/'
import_anim(base+'Meshy_triple_combo.fbx','MeshyTripleCombo')
import_anim(base+'Meshy_jump_best.fbx','MeshyJumpBest')
import_anim(base+'Meshy_locomotion_best.fbx','MeshyLocomotionBest')
