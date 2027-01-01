"""Mutfak bolunmus dolap mesh'lerini /Game/MutfakKit'e aktarir (17.11). EDITOR KAPALIYKEN komut satiriyla calistir:

  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput

Govdeler eski adlarla (K_AltKapi60 ...) uzerine yazar; parcalar <Modul>_door_NN / _drawer_NN adiyla gelir.
Materyal slotlari ADLA baglanir (Ahsap/Metal/Koyu): govdede Metal slotu artik yok, bu yuzden eski aktor
override indeksleri kayardi; sahne betigi aktor override'larini yeniden yazar.
"""
import glob
import os
import unreal as u

KLASOR = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/mutfak_kit_bolunmus"
HEDEF = "/Game/MutfakKit"
MATERYAL = {
    "Ahsap": "/Game/AmbientCG/Wood066/MI_Wood066",
    "Metal": "/Game/AmbientCG/Metal021/MI_Metal021",
    "Koyu": "/Game/AmbientCG/Tiles138/MI_Tiles138",
}

gorevler = []
adlar = []
for f in sorted(glob.glob(KLASOR + "/*.fbx")):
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

print("MUTFAK_IMPORT: %d dosya" % len(gorevler))
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(gorevler)

tamam = 0
for ad in adlar:
    yol = "%s/%s" % (HEDEF, ad)
    sm = u.load_asset(yol)
    if not sm:
        print("MUTFAK_IMPORT: YOK", yol)
        continue
    for i, slot in enumerate(sm.static_materials):
        ad_slot = str(slot.material_slot_name)
        mi = u.load_asset(MATERYAL.get(ad_slot, MATERYAL["Ahsap"]))
        sm.set_material(i, mi)
    u.EditorAssetLibrary.save_loaded_asset(sm, False)
    b = sm.get_bounds()
    print("MUTFAK_IMPORT: tamam %s slot=%s boyut=%s" % (
        ad, [str(s.material_slot_name) for s in sm.static_materials],
        (round(b.box_extent.x * 2), round(b.box_extent.y * 2), round(b.box_extent.z * 2))))
    tamam += 1
print("MUTFAK_IMPORT: BITTI %d/%d" % (tamam, len(adlar)))
