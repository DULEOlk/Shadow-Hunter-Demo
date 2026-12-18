import unreal
for p in ['/Game/Hunter/MeshyGenerated/AnimRig/TripleComboRig.TripleComboRig','/Game/Hunter/PlayableCM/HunterBody.HunterBody']:
 m=unreal.load_asset(p); print('MESH',p,m)
 try:
  sk=m.get_editor_property('skeleton'); print('SK',sk)
  for prop in ['bone_tree','bone_tree_nodes','reference_skeleton','bone_names']:
   try: print(prop,sk.get_editor_property(prop))
   except Exception as e: print(prop,'ERR')
 except Exception as e: print('ERR',e)
