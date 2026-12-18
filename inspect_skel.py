import bpy, sys
for path in sys.argv[sys.argv.index('--')+1:]:
 bpy.ops.wm.read_factory_settings(use_empty=True)
 try: bpy.ops.import_scene.fbx(filepath=path, use_anim=True)
 except Exception as e: print('ERR',path,e); continue
 print('FILE',path)
 for o in bpy.context.scene.objects:
  if o.type=='ARMATURE':
   print('ARM',o.name,'bones',len(o.data.bones))
   print('NAMES',','.join(b.name for b in o.data.bones))
   print('ANIMS',[(a.name,a.frame_start,a.frame_end) for a in bpy.data.actions])
