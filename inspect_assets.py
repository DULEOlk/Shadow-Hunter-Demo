import unreal
lines=[]
for p in ['/Game/Hunter/PlayableCM/HunterBody.HunterBody','/Game/Hunter/PlayableCM/HunterBody_Skeleton.HunterBody_Skeleton','/Game/Hunter/MeshyGenerated/Animations/MeshyTripleCombo.MeshyTripleCombo','/Game/Hunter/MeshyGenerated/Meshy_triple_combo.Meshy_triple_combo']:
 a=unreal.load_asset(p)
 lines.append('ASSET '+p+' = '+str(a))
 if a:
  try:
   sk=a.get_editor_property('skeleton')
   lines.append('SKELETON '+str(sk)+' '+(sk.get_path_name() if sk else ''))
  except Exception as e: lines.append('NO_SK '+str(e))
  try: lines.append('LEN '+str(a.get_editor_property('sequence_length')))
  except: pass
  try: lines.append('BONES '+str(a.get_editor_property('reference_skeleton').get_num()))
  except: pass
open('F:/Epic Games/Unreal Projects/Demo_005/inspect_result.txt','w',encoding='utf-8').write('\n'.join(lines))
