import unreal as u
a=u.AssetToolsHelpers.get_asset_tools()
m=u.load_asset('/Game/Hunter/M_Hunter') if u.EditorAssetLibrary.does_asset_exist('/Game/Hunter/M_Hunter') else a.create_asset('M_Hunter','/Game/Hunter',u.Material,u.MaterialFactoryNew())
m.set_editor_property('used_with_skeletal_mesh',True)
m.set_editor_property('two_sided',True)
e=u.MaterialEditingLibrary
e.delete_all_material_expressions(m)
for cls,key,value,out,y in [(u.MaterialExpressionVectorParameter,'Color',u.LinearColor(.05,.04,.06,1),u.MaterialProperty.MP_BASE_COLOR,0),(u.MaterialExpressionScalarParameter,'Metal',0.0,u.MaterialProperty.MP_METALLIC,180),(u.MaterialExpressionScalarParameter,'Rough',.55,u.MaterialProperty.MP_ROUGHNESS,340)]:
 n=e.create_material_expression(m,cls,-350,y)
 n.set_editor_property('parameter_name',key)
 n.set_editor_property('default_value',value)
 e.connect_material_property(n,'',out)
e.recompile_material(m)
u.EditorAssetLibrary.save_loaded_asset(m)
blade=u.load_asset('/Game/Hunter/SM_HunterSickle')
print('SICKLE_SIZE',blade.get_bounds())
