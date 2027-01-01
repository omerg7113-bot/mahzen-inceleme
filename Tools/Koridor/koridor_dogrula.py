"""Koridor isik/dekor dogrulamasi (EDITORDE calisir, salt okunur).
  exec(open(PROJE + 'Tools/Koridor/koridor_dogrula.py', encoding='utf-8-sig').read())
Parca basi isik/golgeli isik/decal/nesne sayilari, kapi agzinda nesne var mi, eksik varliklar. Kural ihlali = FAIL."""
import traceback
import unreal as u
exec(open(u.SystemLibrary.get_project_directory().replace('\\', '/') + 'Tools/Koridor/koridor_ortak.py', encoding='utf-8-sig').read())

# kurallar (koridor_isik/dekor sabitleriyle uyumlu)
MAKS_GOLGELI = 1
MAKS_DECAL = 6            # ~4 hedef; zemin+duvar+kan+el izi dahil ust sinir
MAKS_KAN = 2
EL_IZI_ARALIK = (3, 5)
MAKS_NESNE = 4            # 1 odak + 3 hikaye
MAKS_SIS = 1
MAKS_TOZ = 1
MAKS_SALINAN = 1          # ALambaSalinimi = golgeli isik; parca basi 1


def icinde(r, x, y, pay=2.0):
    return r[0] - pay <= x <= r[2] + pay and r[1] - pay <= y <= r[3] + pay


def kat_of(z):
    return 1 if z < ZEMIN_Z[2] - 15.0 else 2       # kat-1 nesneleri tavana (z 593) kadar cikar


def calis():
    kap = kapilar()
    acts = [a for a in EAS.get_all_level_actors() if a.get_actor_label().startswith(ETIKET_ONEKI)]
    fail = []; satir = []
    for k in tipler():
        r = k['dikdortgen']; tp = k['tip']
        for kat in (1, 2):
            zf = ZEMIN_Z[1] + (0 if kat == 1 else KAT2_DZ)
            kk = [(kx, ky, kz) for kx, ky, kz in kap if abs(kz - zf) < 120]
            c = dict(isik=0, golgeli=0, decal=0, kan=0, nesne=0, sis=0, toz=0)
            for a in acts:
                l = a.get_actor_location()
                if not icinde(r, l.x, l.y) or kat_of(l.z) != kat: continue
                cn = a.get_class().get_name(); lab = a.get_actor_label()
                if cn == 'PointLight':
                    comp = a.get_component_by_class(u.PointLightComponent)
                    c['isik'] += 1
                    if comp.get_editor_property('cast_shadows'): c['golgeli'] += 1
                elif cn == 'DecalActor':
                    c['decal'] += 1
                    m = a.get_component_by_class(u.DecalComponent).get_decal_material()
                    if m and 'Kan' in m.get_name(): c['kan'] += 1
                elif cn == 'LocalFogVolume': c['sis'] += 1
                elif cn == 'NiagaraActor': c['toz'] += 1
            # dekor nesneleri (etiket Dk_Koridor_<Tip>_D###)
            for a in acts:
                if a.get_class().get_name() != 'StaticMeshActor': continue
                p = a.get_actor_label().split('_')
                if len(p) < 4 or p[3][:1] != 'D': continue
                l = a.get_actor_location()
                if not icinde(r, l.x, l.y) or kat_of(l.z) != kat: continue
                c['nesne'] += 1
                if kapida_mi(l.x, l.y, kk, KAPI_YARICAP - 20): fail.append('%s kat%d: %s kapi agzinda' % (k['ad'], kat, a.get_actor_label()))
                comp = a.static_mesh_component
                if comp.get_collision_enabled() != u.CollisionEnabled.NO_COLLISION: fail.append('%s kat%d: %s carpismasi acik' % (k['ad'], kat, a.get_actor_label()))
                if comp.get_editor_property('can_ever_affect_navigation'): fail.append('%s kat%d: %s navmesh etkisi acik' % (k['ad'], kat, a.get_actor_label()))
            ad = '%-17s %-9s kat%d' % (k['ad'], tp, kat)
            satir.append('%s isik=%d golgeli=%d decal=%d kan=%d nesne=%d sis=%d toz=%d' % (ad, c['isik'], c['golgeli'], c['decal'], c['kan'], c['nesne'], c['sis'], c['toz']))
            if c['golgeli'] > MAKS_GOLGELI: fail.append('%s: golgeli isik %d > %d' % (ad, c['golgeli'], MAKS_GOLGELI))
            if c['golgeli'] > MAKS_SALINAN: fail.append('%s: titreyen/salinan lamba %d > %d' % (ad, c['golgeli'], MAKS_SALINAN))
            if c['decal'] > MAKS_DECAL: fail.append('%s: decal %d > %d' % (ad, c['decal'], MAKS_DECAL))
            if c['kan'] > MAKS_KAN: fail.append('%s: kan decal %d > %d' % (ad, c['kan'], MAKS_KAN))
            if c['nesne'] > MAKS_NESNE: fail.append('%s: nesne %d > %d' % (ad, c['nesne'], MAKS_NESNE))
            if c['sis'] > MAKS_SIS: fail.append('%s: yerel sis %d > %d' % (ad, c['sis'], MAKS_SIS))
            if c['toz'] > MAKS_TOZ: fail.append('%s: toz %d > %d' % (ad, c['toz'], MAKS_TOZ))
            if c['isik'] == 0 and c['nesne'] + c['decal'] > 0: fail.append('%s: dekor var ama isik yok' % ad)
    # eksik varliklar
    eksik = []
    for ad, yollar in (('aplik mesh', ['/Game/StarterContent/Props/SM_Lamp_Wall', '/Game/Fishermans_Cabin/Meshes/OutsideLamp/SM_OutsideLamp_01']),
                       ('el izi decal', ['/Game/Mahzen/Materyal/MI_Mahzen_Decal_ElIzi', '/Game/assetler/Duvar/M_ElIzi']),
                       ('kan decal', ['/Game/assetler/Kan/M_Kan_Decal'])):
        if varlik(yollar) is None: eksik.append(ad)
    if sinif('LocalFogVolume') is None: eksik.append('LocalFogVolume sinifi')
    if sinif('LambaSalinimi') is None: eksik.append('LambaSalinimi sinifi (C++)')
    elif not any(a.get_class().get_name() == 'LambaSalinimi' for a in EAS.get_all_level_actors()): fail.append('haritada ALambaSalinimi yok (titreyen lamba calismaz)')
    cikti = ['=== KORIDOR DOGRULAMA ==='] + satir + ['--- eksik varliklar (atlanan ogeler): %s' % (eksik or 'yok')]
    cikti += ['FAIL: ' + f for f in fail] if fail else ['PASS: tum kurallar saglandi']
    metin = '\n'.join(cikti); print(metin)
    open(PROJE + 'Saved/koridor_dogrula.txt', 'w', encoding='utf-8').write(metin)


try:
    calis()
except Exception:
    traceback.print_exc()
