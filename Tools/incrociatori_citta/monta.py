# Dai fotogrammi al filmato mp4 (24 al secondo), con l'ultima immagine ferma un secondo e mezzo.
import bpy, sys, os
D, P, OUT = sys.argv[sys.argv.index("--") + 1:][:3]; F = sorted(f for f in os.listdir(D) if f.startswith(P + "_") and f.endswith(".png")); sc = bpy.context.scene; se = sc.sequence_editor_create()
st = se.sequences.new_image("f", os.path.join(D, F[0]), 1, 1); [st.elements.append(f) for f in F[1:]]; fi = se.sequences.new_image("u", os.path.join(D, F[-1]), 1, len(F) + 1); fi.frame_final_duration = 36
r = sc.render; r.resolution_x, r.resolution_y, r.resolution_percentage, r.fps = 854, 480, 100, 24; sc.frame_start, sc.frame_end = 1, len(F) + 36; sc.view_settings.view_transform = 'Standard'
r.image_settings.file_format = 'FFMPEG'; r.ffmpeg.format = 'MPEG4'; r.ffmpeg.codec = 'H264'; r.ffmpeg.constant_rate_factor = 'HIGH'; r.ffmpeg.ffmpeg_preset = 'GOOD'; r.filepath = OUT; r.use_sequencer = True; r.use_file_extension = False; bpy.ops.render.render(animation=True); print("FILMATO", OUT, len(F))
