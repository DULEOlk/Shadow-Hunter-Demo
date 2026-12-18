import unreal
out=[]
for a in unreal.EditorAssetLibrary.list_assets('/Game/Hunter/MeshyGenerated', recursive=True, include_folder=False):
 out.append(a)
open('asset_paths.txt','w',encoding='utf-8').write('\n'.join(out))
