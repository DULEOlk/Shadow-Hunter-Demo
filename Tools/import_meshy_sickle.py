import unreal as u
from pathlib import Path
base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'美术素材'/'Hunter'
a=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
path='/Game/Hunter'
def ingest(name,ext):
    t=u.AssetImportTask()
    t.filename=str(base/(name+ext))
    t.destination_path=path
    t.destination_name=name
    t.automated=True
    t.replace_existing=True
    t.save=False
    if ext=='.fbx':
        o=u.FbxImportUI()
        o.automated_import_should_detect_type=False
        o.import_mesh=True
        o.import_as_skeletal=False
        o.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
        o.import_materials=False
        o.import_textures=False
        o.static_mesh_import_data.combine_meshes=True
        o.static_mesh_import_data.auto_generate_collision=False
        t.options=o
        t.factory=u.FbxFactory()
    a.import_asset_tasks([t])
    print('RESULT',t.imported_object_paths)
    return t.get_objects()[0]
m=u.load_asset(path+'/M_Sickle') if lib.does_asset_exist(path+'/M_Sickle') else a.create_asset('M_Sickle',path,u.Material,u.MaterialFactoryNew())
e=u.MaterialEditingLibrary
e.delete_all_material_expressions(m)
P=u.MaterialProperty
for j,(key,kind,outputs) in enumerate([('Color','COLOR',[('RGB',P.MP_BASE_COLOR)]),('Normal','NORMAL',[('RGB',P.MP_NORMAL)]),('ORM','MASKS',[('G',P.MP_ROUGHNESS),('B',P.MP_METALLIC)])]):
    tex=ingest('T_Sickle_'+key,'.png')
    tex.set_editor_property('compression_settings',getattr(u.TextureCompressionSettings,'TC_'+('DEFAULT' if j==0 else 'NORMALMAP' if j==1 else 'MASKS')))
    tex.set_editor_property('srgb',j==0)
    if j==1:tex.set_editor_property('flip_green_channel',True)
    lib.save_loaded_asset(tex,False)
    n=e.create_material_expression(m,u.MaterialExpressionTextureSample,-450,300*j)
    n.set_editor_property('texture',tex)
    n.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
    for channel,prop in outputs:assert e.connect_material_property(n,channel,prop)
e.recompile_material(m)
lib.save_loaded_asset(m,False)
blade=ingest('SM_HunterSickle','.fbx')
print('SIZE',blade.get_bounds(),blade.get_num_triangles(0))
assert blade.get_num_triangles(0)>5000
slot=u.StaticMaterial()
slot.set_editor_property('material_interface',m)
slot.set_editor_property('material_slot_name','SickleSteel')
blade.set_editor_property('static_materials',[slot])
sub=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
if hasattr(sub,'set_lod_material_slot'):sub.set_lod_material_slot(blade,0,0,0)
assert lib.save_loaded_asset(blade,False)
print('SICKLE_OK',blade.get_path_name(),blade.get_material(0).get_path_name())
