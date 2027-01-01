"""Saved/Tur/f_00000.png ... kare dizisini mp4'e cevirir (Blender VSE + dahili FFmpeg)."""
import bpy, os, sys

KLASOR = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Saved/Tur"
CIKIS = r"C:/Users/KULLANICI/Desktop/Mahzen_Tur_5dk.mp4"
FPS = 24

dosyalar = sorted(f for f in os.listdir(KLASOR) if f.startswith("f_") and f.endswith(".png"))
dosyalar = dosyalar[:-10]   # yazilmakta olan son kareleri alma
n = len(dosyalar)
print("KARE", n)

sc = bpy.context.scene
for s in list(bpy.data.scenes):
    pass
sc.render.resolution_x = 1280
sc.render.resolution_y = 720
sc.render.resolution_percentage = 100
sc.render.fps = FPS
sc.frame_start = 1
sc.frame_end = n
if sc.sequence_editor is None:
    sc.sequence_editor_create()
se = sc.sequence_editor
koleksiyon = se.strips if hasattr(se, "strips") else se.sequences
strip = koleksiyon.new_image("tur", os.path.join(KLASOR, dosyalar[0]), 1, 1)
for f in dosyalar[1:]:
    strip.elements.append(f)

# giris/cikis karartma
try:
    strip.blend_type = 'ALPHA_OVER'
except Exception:
    pass

try:
    sc.render.image_settings.media_type = 'VIDEO'
except Exception as e:
    print("media_type", e)
sc.render.image_settings.file_format = 'FFMPEG'
sc.render.image_settings.color_mode = 'RGB'
try:
    sc.render.ffmpeg.gopsize = 24
    sc.render.ffmpeg.use_max_b_frames = False
except Exception as e:
    print('ffmpeg ayar', e)
sc.render.ffmpeg.format = 'MPEG4'
sc.render.ffmpeg.codec = 'H264'
sc.render.ffmpeg.constant_rate_factor = 'HIGH'
sc.render.ffmpeg.ffmpeg_preset = 'GOOD'
sc.render.ffmpeg.audio_codec = 'NONE'
sc.render.filepath = CIKIS
sc.render.use_sequencer = True
bpy.ops.render.render(animation=True)
print("BITTI", CIKIS, os.path.getsize(CIKIS) if os.path.exists(CIKIS) else "YOK")

