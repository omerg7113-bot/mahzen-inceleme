"""Bebegin iskeletli mesh'ini FBX olarak disa aktarir (Blender'da animasyon icin).
Calistirma (editor KAPALI):
UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
"""
import os
import unreal as u

CIKIS = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
os.makedirs(CIKIS, exist_ok=True)

MESH = '/Game/FreeKillerDoll/Asset/Meshes/SKM_KillerDollBase'
sm = u.EditorAssetLibrary.load_asset(MESH)
print('MESH', sm, sm.skeleton.get_path_name() if sm else None)

gorev = u.AssetExportTask()
gorev.object = sm
gorev.filename = os.path.join(CIKIS, 'bebek_iskelet.fbx')
gorev.automated = True
gorev.replace_identical = True
gorev.prompt = False
secenek = u.FbxExportOption()
secenek.set_editor_property('ascii', False)
gorev.options = secenek
ok = u.Exporter.run_asset_export_task(gorev)
print('EXPORT', ok, gorev.filename)

# kemik listesi (Blender tarafinda dogrulama icin)
iskelet = sm.skeleton
kemikler = [str(k) for k in iskelet.get_editor_property('bone_tree')] if False else []
try:
    refs = u.SkeletalMeshEditorSubsystem  # varligini dogrula
except Exception as e:
    print('subsys yok', e)
