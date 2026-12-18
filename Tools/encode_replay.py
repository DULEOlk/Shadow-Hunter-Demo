from pathlib import Path
import bpy
root = Path(__file__).resolve().parents[1]
frames = sorted((root / "Release/Windows/Demo_005/Saved/Screenshots/Windows").glob("ScreenShot[0-9]*.png"))
assert len(frames) >= 816, len(frames)
frames = frames[-816:][24:]
scene = bpy.context.scene
r = scene.render
r.resolution_x, r.resolution_y, r.resolution_percentage = 960, 540, 100
r.fps = 24
scene.frame_start, scene.frame_end = 1, len(frames)
seq = scene.sequence_editor_create()
strip = seq.strips.new_image("Live gameplay",str(frames[0]),1,1)
for frame in frames[1:]:
    strip.elements.append(frame.name)
strip.frame_final_duration = len(frames)
scene.view_settings.view_transform = 'Standard'
if hasattr(r.image_settings, "media_type"):
    r.image_settings.media_type = 'VIDEO'
r.image_settings.file_format = 'FFMPEG'
r.ffmpeg.format = 'MPEG4'
r.ffmpeg.codec = 'H264'
r.ffmpeg.constant_rate_factor = 'HIGH'
r.filepath = str(root / "Release/ShadowHunter.mp4")
bpy.ops.render.render(animation=True)
