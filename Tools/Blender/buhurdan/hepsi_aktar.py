"""Buhurdan v2 + askilik FBX iceri aktarma. EDITOR KAPALIYKEN calistir (MCP ile FBX aktarmak editoru cokertir):
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script="<bu dosya>" -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput
"""
import traceback, unreal as u

KLASOR = 'C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/buhurdan/'
LISTE = [  # (fbx, varlik adi, carpisma: 'kutu' | 'yok')
    ('SM_Buhurdan.fbx', 'SM_Buhurdan', 'yok'),            # asili model: yalniz gorsel (gizli ic kaynak kafaya carpmasin)
    ('SM_Buhurdan_Esya.fbx', 'SM_Buhurdan_Esya', 'kutu'),  # yerdeki esya: Q ile toplanabilsin (isin izi icin carpisma sart)
    ('SM_Askilik.fbx', 'SM_Askilik', 'yok'),
]
try:
    exec(open(KLASOR + 'malzeme_kir_pas.py', encoding='utf-8').read())   # M_Buhurdan_Metal (kir, is, pas)
    p = u.EditorAssetLibrary.load_asset('/Game/Lanet/M_Buhurdan_Metal3') or u.EditorAssetLibrary.load_asset('/Game/Lanet/M_Buhurdan_Pirinc')
    k = u.EditorAssetLibrary.load_asset('/Game/Lanet/M_Buhurdan_Kor')
    mum = u.EditorAssetLibrary.load_asset('/Game/Lanet/M_Buhurdan_Mum')
    print('MATERYAL', bool(p), bool(k), bool(mum))
    for fbx, ad, carpisma in LISTE:
        t = u.AssetImportTask()
        t.filename = KLASOR + fbx
        t.destination_path = '/Game/Lanet'
        t.destination_name = ad
        t.automated = True
        t.replace_existing = True
        t.save = True
        o = u.FbxImportUI()
        o.import_mesh = True
        o.import_materials = False
        o.import_textures = False
        o.import_as_skeletal = False
        t.options = o
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
        sm = u.EditorAssetLibrary.load_asset('/Game/Lanet/' + ad)
        if not sm:
            print('YOK', ad)
            continue
        yeni = []
        for s in sm.static_materials:
            ad_s = str(s.material_slot_name).lower()
            ma = k if 'kor' in ad_s else (mum if 'mum' in ad_s else p)
            yeni.append(u.StaticMaterial(material_interface=ma, material_slot_name=s.material_slot_name))
        sm.set_editor_property('static_materials', yeni)
        u.EditorStaticMeshLibrary.remove_collisions(sm)
        if carpisma == 'kutu':
            u.EditorStaticMeshLibrary.add_simple_collisions(sm, u.ScriptingCollisionShapeType.BOX)
        u.EditorAssetLibrary.save_loaded_asset(sm)
        b = sm.get_bounds()
        print('TAMAM', ad, 'slot', len(sm.static_materials), 'bounds origin', b.origin, 'extent', b.box_extent)
except Exception:
    traceback.print_exc()
