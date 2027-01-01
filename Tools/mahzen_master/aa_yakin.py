"""AA'ya yakin cila: hata duzeltmeleri + ortam taban isigi + tavan texel (EDITORDE, PIE KAPALI, idempotent).
    PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')
    exec(open(PROJE + 'Tools/mahzen_master/aa_yakin.py', encoding='utf-8-sig').read())
Yaptiklari:
  1) HATA: SM_Notes kagit mesh'lerinin materyal slotu bos (None) idi -> WorldGridMaterial (gri/beyaz dama tahtasi) cikiyordu. M_AgedPaper/OldPaper/LinedPaper/SmallPaper/BloodPaper atanir.
  2) HATA: Fishermans_Cabin mutfak tezgahi (SM_Kitchen_Counter_03/04/08/09, 15, 16) ve 'fridge' slotlari WorldGridMaterial idi -> MI_Kitchen_Counter_03/04/05 atanir.
  3) ORTAM: PostProcessVolume ambient cubemap (soguk mavi-gri) AMBIENT_SIDDET: GI kapaliyken ucuz taban isik (fener kapali en karanlik >= 3/255).
  4) TEXEL: MI_Mahzen_Tavan_Siva Tile 300 -> TAVAN_TILE (1024 doku; 1024/85 = 12 texel/cm). Tekrar riski: tavan siva dokusu daha sik tekrarlanir.
Geri alma: Backup/aa_yakin_<tarih>/ (PPV + Config + M_Mahzen_*.uasset); kagit/mutfak slotlari icin eski deger 'None'/WorldGrid idi (geri almak anlamsiz).
Replikasyon/oynanis/ses/harita geometrisine dokunmaz."""
import traceback

import unreal as u

# ---- SABITLER ---------------------------------------------------------------------------------------------
AMBIENT_SIDDET = 0.0   # 21.11: kullanici sadece el fenerini istedi (3.5 sahneyi fazla aydinlatiyordu)
AMBIENT_TINT = (0.55, 0.65, 0.9)
TAVAN_MI = '/Game/Mahzen/Materyal/MI_Mahzen_Tavan_Siva'
TAVAN_TILE = 85.0
KAGIT = [('Meshes/SM_AgedPaper', 'Materials/M_AgedPaper'), ('Meshes/SM_OldPaper', 'Materials/M_OldPaper'),
         ('Meshes/SM_LinedPaper', 'Materials/M_LinedPaper'), ('Meshes/SM_SmallPaper', 'Materials/M_SmallPaper'),
         ('Meshes/SM_BloodPaper', 'Materials/M_BloodPaper')]
CABIN = '/Game/Fishermans_Cabin/Materials/Material_Instances/'
MUTFAK = {  # mesh adi -> atanacak MI (WorldGridMaterial olan slotlara)
    'SM_Kitchen_Counter_03': CABIN + 'Unique/MI_Kitchen_Counter_03', 'SM_Kitchen_Counter_04': CABIN + 'Unique/MI_Kitchen_Counter_03',
    'SM_Kitchen_Counter_08': CABIN + 'Unique/MI_Kitchen_Counter_03', 'SM_Kitchen_Counter_09': CABIN + 'Unique/MI_Kitchen_Counter_03',
    'fridge': CABIN + 'Unique/MI_Kitchen_Counter_03',
    'SM_Kitchen_Counter_15': CABIN + 'Tiling/MI_Kitchen_Counter_05', 'SM_Kitchen_Counter_16': CABIN + 'Tiling/MI_Kitchen_Counter_04',
}
# -----------------------------------------------------------------------------------------------------------
EAL = u.EditorAssetLibrary
EAS = u.get_editor_subsystem(u.EditorActorSubsystem)


def kagitlar():
    for mesh, mat in KAGIT:
        sm, m = u.load_asset('/Game/SM_Notes/' + mesh), u.load_asset('/Game/SM_Notes/' + mat)
        if sm and m:
            if not sm.static_materials[0].material_interface:
                sm.set_material(0, m)
                EAL.save_asset('/Game/SM_Notes/' + mesh)
                print('kagit atandi:', mesh)
        else:
            print('ATLANDI (varlik yok):', mesh, mat)


def mutfak():
    ar = u.AssetRegistryHelpers.get_asset_registry()
    for a in ar.get_assets_by_path('/Game', recursive=True):
        n = str(a.asset_name)
        if n in MUTFAK and str(a.asset_class_path.asset_name) == 'StaticMesh':
            sm = u.load_asset(str(a.package_name))
            hedef = u.load_asset(MUTFAK[n])
            if not hedef:
                print('ATLANDI (MI yok):', MUTFAK[n])
                continue
            for i, x in enumerate(sm.static_materials):
                if x.material_interface and x.material_interface.get_name() == 'WorldGridMaterial':
                    sm.set_material(i, hedef)
                    EAL.save_asset(str(a.package_name))
                    print('mutfak slotu duzeltildi:', n, i)


def ortam():
    cm = u.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap')
    if not cm:
        print('ATLANDI: ambient cubemap yok')
        return
    for a in EAS.get_all_level_actors():
        if isinstance(a, u.PostProcessVolume):
            a.modify(True)
            st = a.get_editor_property('settings')
            st.set_editor_property('override_ambient_cubemap_tint', True)
            st.set_editor_property('override_ambient_cubemap_intensity', True)
            st.set_editor_property('ambient_cubemap', cm)
            st.set_editor_property('ambient_cubemap_tint', u.LinearColor(*AMBIENT_TINT, 1.0))
            st.set_editor_property('ambient_cubemap_intensity', AMBIENT_SIDDET)
            a.set_editor_property('settings', st)
            u.EditorLoadingAndSavingUtils.save_packages([a.get_outermost()], False)
            print('ortam isigi yazildi:', AMBIENT_SIDDET)


def tavan():
    mi = u.load_asset(TAVAN_MI)
    if mi:
        u.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(mi, 'Tile', TAVAN_TILE)
        u.MaterialEditingLibrary.update_material_instance(mi)
        EAL.save_asset(TAVAN_MI)
        print('tavan Tile =', TAVAN_TILE)


try:
    kagitlar()
    mutfak()
    ortam()
    tavan()
except Exception:
    traceback.print_exc()
