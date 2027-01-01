"""Bolunmus mobilya mesh'lerini (SourceAssets/MobilyaBolme/out/*.fbx) /Game/MobilyaBolme'ye aktarir (17.11).
EDITOR KAPALIYKEN komut satiriyla:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
Materyal slotlari ADLA orijinal assetlerin materyallerine baglanir (bilgi.json'daki yuvalar).
"""
import glob
import json
import os
import unreal as u

KOK = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets/MobilyaBolme"
HEDEF = "/Game/MobilyaBolme"

bilgi = json.load(open(KOK + "/bilgi.json", encoding="utf-8"))
SLOT = {}
ILK = {}
for ad, b in bilgi.items():
    for i, (sad, yol) in enumerate(b["yuvalar"]):
        SLOT[sad] = yol
        ILK.setdefault(ad, yol)

gorevler, adlar = [], []
for f in sorted(glob.glob(KOK + "/out/*.fbx")):
    t = u.AssetImportTask()
    t.filename = f
    t.destination_path = HEDEF
    t.replace_existing = True
    t.replace_existing_settings = True
    t.automated = True
    t.save = True
    o = u.FbxImportUI()
    o.import_mesh = True
    o.import_materials = False
    o.import_textures = False
    o.import_as_skeletal = False
    o.import_animations = False
    o.static_mesh_import_data.combine_meshes = True
    o.static_mesh_import_data.auto_generate_collision = True
    t.options = o
    gorevler.append(t)
    adlar.append(os.path.splitext(os.path.basename(f))[0])

print("MOBILYA_IMPORT: %d dosya" % len(gorevler))
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(gorevler)

tamam = 0
for ad in adlar:
    yol = "%s/%s" % (HEDEF, ad)
    sm = u.load_asset(yol)
    if not sm:
        print("MOBILYA_IMPORT: YOK", yol)
        continue
    # hangi orijinal asset ailesi: on ek
    aile = next((k for k in bilgi if ad.startswith(k)), None)
    for i, slot in enumerate(sm.static_materials):
        sad = str(slot.material_slot_name)
        mp = SLOT.get(sad) or (ILK.get(aile) if aile else None)
        if mp:
            sm.set_material(i, u.load_asset(mp))
        else:
            print("MOBILYA_IMPORT: slot eslesmedi", ad, sad)
    u.EditorAssetLibrary.save_loaded_asset(sm, False)
    b = sm.get_bounding_box()
    print("MOBILYA_IMPORT: tamam %s slot=%s sinir=(%d,%d,%d)-(%d,%d,%d)" % (
        ad, [str(s.material_slot_name) for s in sm.static_materials],
        b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z))
    tamam += 1
print("MOBILYA_IMPORT: BITTI %d/%d" % (tamam, len(adlar)))
