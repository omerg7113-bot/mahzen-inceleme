"""bebek_anim_lib klip'lerini /Game/BebekAnim altinda AnimSequence olarak yazar (SK_KillerDoll iskeleti).
UnrealEditor-Cmd ile calistir (editor KAPALI):
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
"""
import os, sys, traceback
import unreal as u
sys.path.insert(0, r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\Tools\BebekAnim")
import importlib, bebek_anim_lib as L
importlib.reload(L)
MODUL = importlib.import_module(os.environ.get('ANIM_MODUL', 'bebek_anim_lib'))      # klip tanimlari (KLIPLER)

SKEL = os.environ.get('ANIM_SKEL', '/Game/FreeKillerDoll/Asset/Meshes/SK_KillerDoll')
HEDEF = os.environ.get('ANIM_HEDEF', '/Game/BebekAnim')
ATLA = ('ik_', 'interaction', 'center_of_mass')     # yardimci kokler: dokunma

def yaz(ad, klip, sk):
    tam = f'{HEDEF}/{ad}'
    if u.EditorAssetLibrary.does_asset_exist(tam):
        u.EditorAssetLibrary.delete_asset(tam)
    fab = u.AnimSequenceFactory(); fab.set_editor_property('target_skeleton', sk)
    seq = u.AssetToolsHelpers.get_asset_tools().create_asset(ad, HEDEF, u.AnimSequence, fab)
    kareler, _ = L.klip_ornekle(klip)
    n = len(kareler)
    ctrl = seq.controller
    ctrl.open_bracket('Bebek anim yaz', False)
    ctrl.set_frame_rate(u.FrameRate(L.FPS, 1), False)
    ctrl.set_number_of_frames(u.FrameNumber(n - 1), False)
    yazilan = 0
    for b in L.SIRA:
        if b in L.BOZUK or b == 'root' or b.startswith(ATLA): continue
        ctrl.add_bone_curve(u.Name(b), False)
        pos = [u.Vector(*kareler[i][b][0]) for i in range(n)]
        rot = [u.Quat(*kareler[i][b][1]) for i in range(n)]
        scl = [u.Vector(1, 1, 1) for _ in range(n)]
        ctrl.set_bone_track_keys(u.Name(b), pos, rot, scl, False)
        yazilan += 1
    ctrl.close_bracket(False)
    seq.modify(True)
    u.EditorAssetLibrary.save_loaded_asset(seq, False)
    print('ANIM_YAZILDI', ad, 'kare', n, 'iz', yazilan, 'sure', seq.get_play_length())

sk = u.EditorAssetLibrary.load_asset(SKEL)
print('SK', SKEL, sk, 'HEDEF', HEDEF, 'klip', list(MODUL.KLIPLER))
for ad, klip in MODUL.KLIPLER.items():
    try:
        yaz(ad, klip, sk)
    except Exception:
        print('ANIM_HATA', ad); traceback.print_exc()
