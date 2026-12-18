import unreal, os
arr=unreal.EditorAssetLibrary.list_assets('/Game/Hunter/MeshyGenerated/Animations',recursive=True,include_folder=False)
with open('F:/Epic Games/Unreal Projects/Demo_005/paths.txt','w') as f:
 for x in arr: f.write(str(x)+'\n')
