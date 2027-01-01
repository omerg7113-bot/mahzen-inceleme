"""Malzeme + pozlama cilasi (EDITORDE calisir, idempotent; PIE KAPALI olmali).
    exec(open(PROJE + 'Tools/Koridor/malzeme_cila.py', encoding='utf-8-sig').read())
Yaptigi (hepsi sabitlerden; tekrar calistirmak ayni sonucu verir):
  1) PostProcessVolume sabit pozlama (min=max) POZLAMA degerine (olcumle secildi, bkz docs/GORSEL_CILA_UYGULAMA.md)
  2) Tavan sivasi: parlaklik + islaklik dusurulur (fener altinda "kagit" parlamasi azalir)
  3) Kan decal malzemesi: ince/kalin kan rengi koyulastirilir (doygun parlak kirmizi -> koyu); eski renk bulunmazsa atlanir
  4) Kan decal'i (ZeminKan_*) koridor/hol basina en cok 1-2 olacak sekilde seyreltilir (KAN_KALAN adet birakilir)
Geometriye, oynanisa, replikasyona dokunmaz. Eksik varlik varsa o adim ATLANIR ve yazdirilir."""
import random
import traceback

import unreal as u

# ---- SABITLER ---------------------------------------------------------------------------------------------
POZLAMA = 0.4                       # sabit pozlama (buyuk = daha karanlik). 0.4: 5 nokta ort. luma ~29/255
TAVAN_MI = '/Game/Mahzen/Materyal/MI_Mahzen_Tavan_Siva'
TAVAN_PARLAKLIK = 0.075             # eski 0.09
TAVAN_ISLAKLIK = 0.30               # eski 0.50
KAN_MAT = '/Game/assetler/Kan/M_Kan_Decal'
KAN_ESKI_YENI = [('float3(0.055, 0.009, 0.004)', 'float3(0.030, 0.0045, 0.0025)'),
                 ('float3(0.018, 0.0015, 0.0008)', 'float3(0.010, 0.0008, 0.0004)')]
KAN_KALAN = 14                      # ZeminKan_* decal'inden birakilacak adet
# -----------------------------------------------------------------------------------------------------------

EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
L = u.MaterialEditingLibrary
atlanan = []

try:
    # 1) pozlama
    n = 0
    for a in EAS.get_all_level_actors():
        if isinstance(a, u.PostProcessVolume):
            a.modify(True)
            st = a.get_editor_property('settings')
            st.set_editor_property('auto_exposure_min_brightness', POZLAMA)
            st.set_editor_property('auto_exposure_max_brightness', POZLAMA)
            a.set_editor_property('settings', st)
            u.EditorLoadingAndSavingUtils.save_packages([a.get_outermost()], False)
            n += 1
    print('pozlama %.2f -> %d volume' % (POZLAMA, n))

    # 2) tavan
    mi = u.load_asset(TAVAN_MI)
    if mi:
        L.set_material_instance_scalar_parameter_value(mi, 'Parlaklik', TAVAN_PARLAKLIK)
        L.set_material_instance_scalar_parameter_value(mi, 'Islaklik', TAVAN_ISLAKLIK)
        L.update_material_instance(mi)
        u.EditorAssetLibrary.save_asset(TAVAN_MI)
        print('tavan ok')
    else:
        atlanan.append('tavan MI yok: ' + TAVAN_MI)

    # 3) kan rengi
    m = u.load_asset(KAN_MAT)
    if m:
        b = L.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR)
        kod = b.get_editor_property('code')
        degisti = False
        for eski, yeni in KAN_ESKI_YENI:
            if eski in kod:
                kod = kod.replace(eski, yeni)
                degisti = True
        if degisti:
            b.set_editor_property('code', kod)
            L.recompile_material(m)
            u.EditorAssetLibrary.save_asset(KAN_MAT)
            print('kan rengi koyulasti')
        else:
            print('kan rengi zaten guncel / kalip bulunamadi (atlandi)')
    else:
        atlanan.append('kan malzemesi yok: ' + KAN_MAT)

    # 4) kan decal seyreltme
    kan = [a for a in EAS.get_all_level_actors() if a.get_actor_label().startswith('ZeminKan_')]
    if len(kan) > KAN_KALAN:
        random.seed(9)
        random.shuffle(kan)
        for a in kan[KAN_KALAN:]:
            EAS.destroy_actor(a)
        print('kan decal %d -> %d' % (len(kan), KAN_KALAN))
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
except Exception:
    traceback.print_exc()
for x in atlanan:
    print('ATLANDI:', x)
