"""Tools/Blender/gorev_kit/*.fbx -> /Game/GorevKit (static mesh), materyal yuvalari ADLA baglanir. EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
"""
import glob
import os
import unreal as u

KOK = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/gorev_kit"
HEDEF = "/Game/GorevKit"
MAT = {   # mat MI_GK_* (M_G_Master'dan; python ile olusturuldu: Demir, Gri, Pirinc, Kirmizi, Mavi, Sari, Seramik, Ahsap)
    "Koyu": "/Game/GorevKit/MI_GK_Demir",
    "Metal": "/Game/GorevKit/MI_GK_Gri",
    "Pirinc": "/Game/GorevKit/MI_GK_Pirinc",
    "Kirmizi": "/Game/GorevKit/MI_GK_Kirmizi",
    "Mavi": "/Game/GorevKit/MI_GK_Mavi",
    "Sari": "/Game/GorevKit/MI_GK_Sari",
    "Seramik": "/Game/GorevKit/MI_GK_Seramik",
    "Ahsap": "/Game/GorevKit/MI_GK_Ahsap",
}

gorevler, adlar = [], []
for f in sorted(glob.glob(KOK + "/*.fbx")):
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

print("GOREVKIT_IMPORT: %d dosya" % len(gorevler))
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(gorevler)

for ad in adlar:
    yol = "%s/%s" % (HEDEF, ad)
    sm = u.load_asset(yol)
    if not sm:
        print("GOREVKIT_IMPORT: YOK", yol)
        continue
    for i, slot in enumerate(sm.static_materials):
        mp = MAT.get(str(slot.material_slot_name))
        mi = u.load_asset(mp) if mp else None
        if mi:
            sm.set_material(i, mi)
        else:
            print("GOREVKIT_IMPORT: materyal yok", ad, slot.material_slot_name)
    u.EditorAssetLibrary.save_loaded_asset(sm)
    print("GOREVKIT_IMPORT: tamam", ad, [str(s.material_slot_name) for s in sm.static_materials])
