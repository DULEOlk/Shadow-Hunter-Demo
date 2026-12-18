import bpy,sys
p=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.read_factory_settings(use_empty=True)
for fn in p:
 bpy.ops.import_scene.fbx(filepath=fn,use_anim=True)
 print('FILE',fn)
 for a in bpy.data.actions:
  print('ACTION',a.name,'slots',len(a.slots),'range',tuple(a.frame_range))
