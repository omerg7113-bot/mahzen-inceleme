"""SourceAssets/SesKutuphanesi/gorev/*.wav -> /Game/Audio/Gorev (SoundWave). EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput"""
import glob, os
import unreal as u

KOK = "C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets/SesKutuphanesi/gorev"
gorevler = []
for f in sorted(glob.glob(KOK + "/*.wav")):
    t = u.AssetImportTask()
    t.filename = f
    t.destination_path = "/Game/Audio/Gorev"
    t.replace_existing = True
    t.automated = True
    t.save = True
    gorevler.append(t)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(gorevler)
for f in sorted(glob.glob(KOK + "/*.wav")):
    ad = os.path.splitext(os.path.basename(f))[0]
    print("GOREVSES_IMPORT:", ad, bool(u.load_asset("/Game/Audio/Gorev/" + ad)))
