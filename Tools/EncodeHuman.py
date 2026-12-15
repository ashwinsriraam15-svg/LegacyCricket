"""Run with Blender in background after -FullFilm -HumanRun=HumanReel. Only sequence real captured frames."""
from pathlib import Path
import bpy
import re

base = Path(__file__).resolve().parents[1] / "Saved"
target = base / "Human/HumanReel"
log = (base / "Logs" / "HumanReel.log").read_text(errors="replace")
count = int(re.findall(r"LIVE_FILM frames=(\d+)", log)[-1])
frames = [target / "Frames" / f"Ball{i:04d}.png" for i in range(count)]
if not all(frame.is_file() for frame in frames):
    raise RuntimeError("Missing Unreal capture")
scene = bpy.context.scene
render = scene.render
first = bpy.data.images.load(str(frames[0]))
render.resolution_x, render.resolution_y = first.size
render.resolution_percentage = 100
render.fps = 24
render.use_sequencer = True
scene.view_settings.view_transform = "Standard"
scene.frame_start, scene.frame_end = 1, count
strip = scene.sequence_editor_create().strips.new_image("Human Player", str(frames[0]), 1, 1)
for frame in frames[1:]:
    strip.elements.append(frame.name)
strip.frame_final_duration = count
if hasattr(render.image_settings, "media_type"):
    render.image_settings.media_type = "VIDEO"
render.image_settings.file_format = "FFMPEG"
render.ffmpeg.format = "MPEG4"
render.ffmpeg.codec = "H264"
render.ffmpeg.constant_rate_factor = "HIGH"
render.filepath = str(target / "HumanPlayer.mp4")
bpy.ops.render.render(animation=True)
print("ENCODED", count, render.filepath)

