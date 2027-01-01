"""SesKaynak/mobilya_out/*.wav -> /Game/Audio/Mobilya (17.11). Editor KAPALIYKEN UnrealEditor-Cmd -run=pythonscript ile."""
import glob
import os
import unreal as u

KOK = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SesKaynak/mobilya_out"
gorevler = []
for f in sorted(glob.glob(KOK + "/*.wav")):
    t = u.AssetImportTask()
    t.filename = f
    t.destination_path = "/Game/Audio/Mobilya"
    t.replace_existing = True
    t.automated = True
    t.save = True
    gorevler.append(t)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(gorevler)
tamam = 0
for f in sorted(glob.glob(KOK + "/*.wav")):
    ad = os.path.splitext(os.path.basename(f))[0]
    a = u.load_asset("/Game/Audio/Mobilya/" + ad)
    print("MOBSES:", ad, "OK" if a else "YOK", a.get_editor_property("duration") if a else "")
    tamam += 1 if a else 0
print("MOBSES: BITTI", tamam)
