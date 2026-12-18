import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/Hunter/PlayableCM'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
def ingest(file,name,options=None):
    task=u.AssetImportTask()
    task.filename=str(file)
    task.destination_path=dest
    task.destination_name=name
    task.automated=True
    task.replace_existing=True
    task.save=True
    if options:
        task.options=options
        task.factory=u.FbxFactory()
    tools.import_asset_tasks([task])
    u.log_warning('REPORT '+str(task.imported_object_paths))
    return task.get_objects()[0]
tex=ingest(root/'美术素材/Hunter/Meshy_walk.fbm/Material_0_baseColor.png','T_Hunter')
mat=lib.load_asset(dest+'/M_Coat') if lib.does_asset_exist(dest+'/M_Coat') else tools.create_asset('M_Coat',dest,u.Material,u.MaterialFactoryNew())
e=u.MaterialEditingLibrary
e.delete_all_material_expressions(mat)
mat.set_editor_property('used_with_skeletal_mesh',True)
mat.set_editor_property('two_sided',True)
node=e.create_material_expression(mat,u.MaterialExpressionTextureSample,-400,0)
node.set_editor_property('texture',tex)
assert e.connect_material_property(node,'RGB',u.MaterialProperty.MP_BASE_COLOR)
e.recompile_material(mat)
lib.save_loaded_asset(mat,False)
for key in ['Body','Walk','Run','Stop','Idle','Jump','Fall','Land']:
    body=key=='Body'
    o=u.FbxImportUI()
    o.automated_import_should_detect_type=False
    o.import_as_skeletal=True
    o.import_mesh=body
    o.import_animations=not body
    o.import_materials=False
    o.import_textures=False
    o.create_physics_asset=False
    o.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if body else u.FBXImportType.FBXIT_ANIMATION
    if not body:o.skeleton=skel
    asset=ingest(root/'Saved'/('Hunter'+('Walk' if body else key)+'.fbx'),'Hunter'+key,o)
    if body:
        skel=asset.get_editor_property('skeleton')
        slots=list(asset.get_editor_property('materials'))
        for index,slot in enumerate(slots):
            new_slot=u.SkeletalMaterial()
            new_slot.set_editor_property('material_interface',mat)
            new_slot.set_editor_property('material_slot_name',slot.material_slot_name)
            slots[index]=new_slot
        asset.set_editor_property('materials',slots)
        lib.save_loaded_asset(skel,False)
        lib.save_loaded_asset(asset,False)
    else:
        assert isinstance(asset,u.AnimSequence) and asset.get_play_length()>0 and asset.get_editor_property('skeleton')==skel

