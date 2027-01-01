"""EDITORDE calisir (MCP): UAL/Mixamo (MH_Kiz'e retarget edilmis) kliplerinden el verisi cikarir ve
Source/MyProject2/ElKlipVerisi.h olarak yazar (ElBileseni parmak kivrimi + bilek yolu icin).
  exec(open(PROJE + 'Tools/Klip/el_klip_cikar.py', encoding='utf-8-sig').read())
Klip -> eylem eslemesi KLIPLER'de. Yeni (Mixamo) klip eklemek: asset yolunu yaz, tekrar calistir."""
import math, traceback
import unreal as u

PROJE = u.SystemLibrary.get_project_directory().replace(chr(92), '/')
N = 24
# (ElPozu adi, asset, aktif el)   aktif el: 'l' sol (etkilesim eli), 'r' sag (fener eli)
# (ElPozu, parmak klibi [UAL: parmak ayrintisi iyi], bilek klibi [Mixamo: kol/bilek yoruntusu iyi])
KLIPLER = [
    ('Al',    '/Game/UAL/MH/UAL1_PickUp_Table', '/Game/Mixamo/MH/MH_pickup'),
    ('Bas',   '/Game/UAL/MH/UAL1_Interact',     '/Game/Mixamo/MH/MH_button'),
    ('Tut',   '/Game/UAL/MH/UAL2_Chest_Open',   '/Game/Mixamo/MH/MH_lever'),
    ('Itme',  '/Game/UAL/MH/UAL1_Push_Loop',    '/Game/Mixamo/MH/MH_opendoor'),
    ('Fener', '/Game/UAL/MH/UAL1_Idle_Torch_Loop', None),
]
PARMAK = ['index', 'middle', 'ring', 'pinky', 'thumb']
OPT = u.AnimPoseEvaluationOptions()


def quat_aci(q):
    w = max(-1.0, min(1.0, abs(q.w)))
    return math.degrees(2.0 * math.acos(w))


def baz(anim):
    """Karakterin ileri/sag yonu: sol ayak bilegi -> parmak ucu (yatay)."""
    pose = u.AnimPoseExtensions.get_anim_pose_at_time(anim, 0.0, OPT)
    W = u.AnimPoseSpaces.WORLD
    gv = lambda b: u.AnimPoseExtensions.get_bone_pose(pose, b, W).translation
    a, b = gv('foot_l'), gv('ball_l')
    f = [b.x - a.x, b.y - a.y]
    n = math.hypot(f[0], f[1]) or 1.0
    f = [f[0] / n, f[1] / n]
    return f, [f[1], -f[0]]   # sag = ileri x yukari(Z)  (UE sol-el koordinati: sag = (fy, -fx))


def ornekle(anim, t, yan, B):
    pose = u.AnimPoseExtensions.get_anim_pose_at_time(anim, t, OPT)
    W, L = u.AnimPoseSpaces.WORLD, u.AnimPoseSpaces.LOCAL
    gv = lambda b: u.AnimPoseExtensions.get_bone_pose(pose, b, W).translation
    gogus = gv('spine_05')
    el = gv('hand_' + yan)
    d = [el.x - gogus.x, el.y - gogus.y, el.z - gogus.z]
    f, r = B
    bilek = [d[0] * f[0] + d[1] * f[1], d[0] * r[0] + d[1] * r[1], d[2]]   # ileri, sag, yukari (cm)
    kivrim = []
    for p in PARMAK:
        toplam = 0.0
        zincir = ['thumb_01', 'thumb_02', 'thumb_03'] if p == 'thumb' else [p + '_01', p + '_02', p + '_03']
        for k in zincir:
            tr = u.AnimPoseExtensions.get_relative_to_ref_pose_transform(pose, k + '_' + yan, L)
            toplam += quat_aci(tr.rotation)
        kivrim.append(max(0.0, min(1.0, toplam / (200.0 if p != 'thumb' else 130.0))))
    return bilek, kivrim


def tek(yol, ad, el):
    anim = u.load_asset(yol)
    if not anim:
        print('YOK', yol); return None
    sure = anim.get_editor_property('sequence_length')
    B = baz(anim)
    yanlar = ['r', 'l'] if el == 'auto' else [el]
    en = None
    for yan in yanlar:
        ts = [sure * i / (N - 1) for i in range(N)]
        veri = [ornekle(anim, t, yan, B) for t in ts]
        ileri = [v[0][0] for v in veri]
        hareket = max(ileri) - min(ileri) + sum(max(v[1]) for v in veri) / N
        if en is None or hareket > en[0]:
            en = (hareket, yan, veri)
    _, yan, veri = en
    ileri = [v[0][0] for v in veri]
    temas = max(range(N), key=lambda i: ileri[i]) if ad != 'Fener' else 0
    print(ad, yol.split('/')[-1], 'el', yan, 'sure', round(sure, 2), 'temas', temas, 'ileri aralik', round(min(ileri), 1), round(max(ileri), 1),
          'kivrim temas', [round(x, 2) for x in veri[temas][1]])
    return (yan, temas, veri)


def isle():
    cikti = []
    for ad, parmak_yol, bilek_yol in KLIPLER:
        pk = tek(parmak_yol, ad, 'r' if ad == 'Fener' else 'auto')
        bl = tek(bilek_yol, ad, 'auto') if bilek_yol else None
        if pk:
            cikti.append((ad, pk, bl))
    return cikti


def yaz(cikti):
    s = ['// OTOMATIK URETILDI: Tools/Klip/el_klip_cikar.py. Parmak kivrimi (UAL) + bilek yoruntusu (Mixamo). Elle duzenleme.', '#pragma once', '',
         'struct FElKlipKare { float Bilek[3]; float Kivrim[5]; };',
         'struct FElKlip { const TCHAR* Ad; bool bSag; int32 Temas; int32 Adet; const FElKlipKare* Kareler;',
         '                bool bBilekVar; bool bBilekSag; int32 BilekTemas; const FElKlipKare* BilekKareler; };', '']
    def dizi(ad, veri, onek):
        s.append(f'static const FElKlipKare {onek}_{ad}[{N}] = {{')
        for b, k in veri:
            s.append(chr(9) + '{ { %.2ff, %.2ff, %.2ff }, { %s } },' % (b[0], b[1], b[2], ', '.join('%.3ff' % x for x in k)))
        s.append('};')
    for ad, pk, bl in cikti:
        dizi(ad, pk[2], 'GKlip')
        if bl: dizi(ad, bl[2], 'GBilek')
    s.append('static const FElKlip GElKlipleri[] = {')
    for ad, pk, bl in cikti:
        if bl:
            s.append(chr(9) + f'{{ TEXT("{ad}"), {"true" if pk[0]=="r" else "false"}, {pk[1]}, {N}, GKlip_{ad}, true, {"true" if bl[0]=="r" else "false"}, {bl[1]}, GBilek_{ad} }},')
        else:
            s.append(chr(9) + f'{{ TEXT("{ad}"), {"true" if pk[0]=="r" else "false"}, {pk[1]}, {N}, GKlip_{ad}, false, false, 0, nullptr }},')
    s.append('};')
    open(PROJE + 'Source/MyProject2/ElKlipVerisi.h', 'w', encoding='utf-8').write(chr(10).join(s) + chr(10))
    print('yazildi ElKlipVerisi.h')


try:
    yaz(isle())
except Exception:
    traceback.print_exc()
