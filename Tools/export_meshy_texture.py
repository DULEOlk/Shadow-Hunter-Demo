import bpy
p=r'F:\\Epic Games\\Unreal Projects\\Demo_005\\美术素材\\Hunter\\Hunter_Meshy.blend'
bpy.ops.wm.open_mainfile(filepath=p)
out=r'F:\\Epic Games\\Unreal Projects\\Demo_005\\美术素材\\Hunter\\Meshy_BaseColor.png'
img=bpy.data.images.get('Image_0')
img.filepath_raw=out
img.file_format='PNG'
img.save()
print('SAVED',out,img.size[:])
