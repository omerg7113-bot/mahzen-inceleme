"""Mutfak dolaplarini GOVDE + ayri KAPAK/CEKMECE parcalarina boler (17.11).

Neden: eski modullerde kapaklar/cekmeceler govdeyle tek mesh'ti; AMobilyaYoneticisi tum blogu yana kaydiriyordu.
Cikti (Tools/Blender/mutfak_kit_bolunmus/):
  - govdeler: eski mesh adlariyla (K_AltKapi60, K_AltCekmece60, K_UstKapi60 ...) ama kapaksiz + koyu ic yuzey
  - parcalar: <Modul>_door_NN / <Modul>_drawer_NN  (isim kalibi AMobilyaYoneticisi'nin tanidigi kalip)
Hepsinin orijini modulun orijiniyle AYNI (arka-orta-alt) -> parca aktoru modul aktoruyle ayni transform.

Calistir: blender --background --python mutfak_kit_bolunmus.py
"""
import os, re, sys

KAYNAK = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/mutfak_kit.py"
txt = open(KAYNAK, encoding="utf-8").read()
txt = txt.split("# --- uret")[0]                      # yalniz tanimlar, eski ihracat yok
txt = txt.replace('OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/mutfak_kit"',
                  'OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/mutfak_kit_bolunmus"')
g = {"__name__": "mutfak_kit_ic"}
exec(compile(txt, KAYNAK, "exec"), g)
B, export, alt_govde = g["B"], g["export"], g["alt_govde"]
D, HB, FY = g["D"], g["HB"], g["FY"]

CIKTI = []


TT = 0.018   # kabuk levha kalinligi


def kabuk_alt(b, w, nm):
    """Alt dolap: ayaklik + ICI BOS kabuk (yanlar, arka, taban, ust) + raf (cekmeceli modulde raf yok). Onu kapak/cekmeceler kapatir."""
    b.box(0, -D / 2 + 0.04, 0.045, w - 0.02, D - 0.10, 0.09, 'Koyu')                        # ayaklik
    z0, z1 = 0.09, HB
    zc, h = (z0 + z1) / 2, z1 - z0
    b.box(-(w / 2 - TT / 2), -D / 2, zc, TT, D, h, 'Ahsap')                                  # sol
    b.box((w / 2 - TT / 2), -D / 2, zc, TT, D, h, 'Ahsap')                                   # sag
    b.box(0, -TT / 2, zc, w - 2 * TT, TT, h, 'Ahsap')                                        # arka
    b.box(0, -D / 2, z0 + TT / 2, w - 2 * TT, D - 0.03, TT, 'Ahsap')                         # taban
    b.box(0, -D / 2, z1 - TT / 2, w - 2 * TT, D - 0.03, TT, 'Ahsap')                         # ust
    if "Cekmece" not in nm:
        b.box(0, -D / 2 + 0.01, zc, w - 2 * TT, D - 0.06, TT, 'Ahsap')                       # orta raf


def kabuk_ust(b, w, Dp, H):
    """Ust dolap: ici bos kabuk + raf."""
    b.box(-(w / 2 - TT / 2), -Dp / 2, H / 2, TT, Dp, H, 'Ahsap')
    b.box((w / 2 - TT / 2), -Dp / 2, H / 2, TT, Dp, H, 'Ahsap')
    b.box(0, -TT / 2, H / 2, w - 2 * TT, TT, H, 'Ahsap')
    b.box(0, -Dp / 2, TT / 2, w - 2 * TT, Dp - 0.03, TT, 'Ahsap')
    b.box(0, -Dp / 2, H - TT / 2, w - 2 * TT, Dp - 0.03, TT, 'Ahsap')
    b.box(0, -Dp / 2 + 0.01, H / 2, w - 2 * TT, Dp - 0.06, TT, 'Ahsap')


def koyu_ic(b, w, zc, h, y):
    """Kapak/cekmece acilinca gorunen koyu ic yuz (kapalayken kapaklarin arkasinda kalir)."""
    b.box(0, y - 0.002, zc, w - 0.03, 0.004, h, 'Koyu')


def govde_alt(w, nm):
    b = B(nm)
    kabuk_alt(b, w, nm)
    return b.finish()


def govde_ust(w, nm, Dp=0.33, H=0.70):
    b = B(nm)
    kabuk_ust(b, w, Dp, H)
    return b.finish()


def kapi_parca(nm, cx, cz, w, h, yf, knob_side):
    b = B(nm)
    b.shaker(cx, cz, w, h, yf, 'Ahsap', knob_side=knob_side)
    return b.finish()


def cekmece_parcalari(w, modul, n=5):
    """Ayri cekmeceler: on yuz + arkasinda acik kutu (cekilince bos cekmece gorunsun)."""
    top, bot = HB - 0.02, 0.10
    hs = [0.14] + [(top - bot - 0.14) / (n - 1)] * (n - 1)
    z = top
    cikti = []
    for i, h in enumerate(hs):
        b = B("%s_drawer_%02d" % (modul, i + 1))
        zc = z - h / 2
        b.shaker(0, zc, w - 0.004, h - 0.006, FY, 'Ahsap', knob=False, fr=0.04)
        b.cyl(0, FY - 0.032 - 0.012, zc, 0.012, 0.024, 'Metal', axis='y', seg=14)
        b.cyl(0, FY - 0.032 - 0.032, zc, 0.019, 0.016, 'Metal', axis='y', seg=14)
        # kutu: on yuzun ARKASINA (+Y) dogru
        bw, bd, bh, t = w - 0.07, 0.46, h - 0.05, 0.012
        yc = FY + bd / 2
        zb = zc - bh / 2
        b.box(0, yc, zb + t / 2, bw, bd, t, 'Ahsap')                         # taban
        b.box(-(bw / 2 - t / 2), yc, zc, t, bd, bh, 'Ahsap')                  # sol yan
        b.box((bw / 2 - t / 2), yc, zc, t, bd, bh, 'Ahsap')                   # sag yan
        b.box(0, FY + bd - t / 2, zc, bw, t, bh, 'Ahsap')                     # arka
        cikti.append(b.finish())
        z -= h
    return cikti


# --- govdeler (eski adlarla) + parcalar
CIKTI += [govde_alt(0.60, "K_AltKapi60"), govde_alt(0.90, "K_AltKapi90"), govde_alt(0.40, "K_AltKapi40"),
          govde_alt(0.60, "K_AltCekmece60"), govde_alt(0.90, "K_AltEvye90")]
CIKTI += [govde_ust(0.60, "K_UstKapi60"), govde_ust(0.90, "K_UstKapi90")]

zk = 0.09 + (HB - 0.09) / 2
hk = HB - 0.10
# alt kapaklar
CIKTI += [kapi_parca("K_AltKapi60_door_01", 0, zk, 0.596, hk, FY, 1)]
CIKTI += [kapi_parca("K_AltKapi40_door_01", 0, zk, 0.396, hk, FY, 1)]
for modul in ("K_AltKapi90", "K_AltEvye90"):
    hw = 0.90 / 2
    CIKTI += [kapi_parca(modul + "_door_01", -hw / 2, zk, hw - 0.004, hk, FY, 1),
              kapi_parca(modul + "_door_02", hw / 2, zk, hw - 0.004, hk, FY, -1)]
# cekmeceler
CIKTI += cekmece_parcalari(0.60, "K_AltCekmece60")
# ust kapaklar
Dp, H = 0.33, 0.70
CIKTI += [kapi_parca("K_UstKapi60_door_01", 0, H / 2, 0.596, H - 0.01, -Dp, 1)]
hw = 0.90 / 2
CIKTI += [kapi_parca("K_UstKapi90_door_01", -hw / 2, H / 2, hw - 0.004, H - 0.01, -Dp, 1),
          kapi_parca("K_UstKapi90_door_02", hw / 2, H / 2, hw - 0.004, H - 0.01, -Dp, -1)]

for ob in CIKTI:
    export(ob)
    print("EXPORT", ob.name, len(ob.data.polygons), "poly")
print("BITTI", len(CIKTI))
