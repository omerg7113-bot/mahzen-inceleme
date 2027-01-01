"""Acilabilen ic pencere kiti (04.12). blender --background --python pencere_kit.py
Ag sinifi kit.py'den alinir (UE cm + UE eksenleri). Yerel eksenler: X genislik, Y derinlik (oda yuzunden duvarin icine +Y),
Z yukseklik; orijin = acikligin ortasi, oda yuzunde. Boylece her pencere ayni donusle yerlestirilir.
Cikti: Saved/PencereKit/fbx/{SM_Pencere_Kasa, SM_Pencere_door_01, SM_Pencere_door_02, SM_PencereSabit_Kasa, ..._Kanat_A/B}.fbx
Mobilya yoneticisi `_door_NN` adli parcalari mentesesinden odaya dogru acar; govde = SM_Pencere_Kasa.
"""
import math
import os
import sys

KOK = os.path.dirname(os.path.abspath(__file__))
kaynak = open(os.path.join(KOK, "kit.py"), encoding="utf-8").read().split("# ------------------------------------------------------------------ EV DISI")[0]
ns = {"__file__": os.path.join(KOK, "kit.py"), "__name__": "kit_ag"}
exec(compile(kaynak, "kit.py", "exec"), ns)
Ag = ns["Ag"]
ns["DOSEME"]["PN_Cam"] = 100.0
ns["DOSEME"]["MD_Brass"] = 100.0
ns["CIKTI"] = os.path.normpath(os.path.join(KOK, "..", "..", "Saved", "PencereKit", "fbx"))
os.makedirs(ns["CIKTI"], exist_ok=True)

W, H, D = 96.0, 128.0, 14.0          # acikliga oturan kasa
ST = 7.0                              # kasa kalinligi
KT = 4.0                              # kanat kalinligi


def kasa(ad):
    g = Ag()
    hw, hh = W / 2, H / 2
    g.ara("MD_Trim", -hw, -hw + ST, 0, D, -hh, hh)
    g.ara("MD_Trim", hw - ST, hw, 0, D, -hh, hh)
    g.ara("MD_Trim", -hw + ST, hw - ST, 0, D, hh - ST, hh)
    g.ara("MD_Trim", -hw + ST, hw - ST, 0, D, -hh, -hh + ST)
    # kasanin arkasinda (duvarin icindeki) kanat arkasi dolgusu: kanatlar acilinca arka cizgi bos gorunmesin
    g.ara("MD_Trim", -hw + ST, hw - ST, D - 2.0, D, hh - ST - 0.5, hh - ST)        # ince fitil (ust)
    # denizlik: odaya 9 cm cikinti
    g.ara("MD_Trim", -hw - 6, hw + 6, -9, D, -hh - 4, -hh)
    # oda tarafi pervaz (casing): 2 cm cikinti
    g.ara("MD_Trim", -hw - 6, -hw, -2, 0, -hh, hh + 7)
    g.ara("MD_Trim", hw, hw + 6, -2, 0, -hh, hh + 7)
    g.ara("MD_Trim", -hw - 6, hw + 6, -2.5, 0, hh, hh + 7)
    g.yaz(ad)


def kanat(ad, sol, cam="PN_Cam"):
    """sol=True: -X yari (menteseli kenar -X). Sag kanat aynadir."""
    g = Ag()
    s = -1.0 if sol else 1.0
    ic = W / 2 - ST                      # kasa ic yarisi (41)
    x_dis = s * (ic - 0.2)               # mentese kenari
    x_orta = s * 0.3                     # birlesme kenari
    zh = (H / 2 - ST) - 0.2              # kanat yari yuksekligi (56.8)
    kenar, birl, ust = 5.0, 4.0, 6.0

    def X(a, b):
        return (min(a, b), max(a, b))

    ic0 = x_dis - s * kenar              # cam alani: mentese dikmesinin ic yuzu
    ic1 = x_orta + s * birl              # cam alani: birlesme dikmesinin ic yuzu
    g.ara("MD_Trim", *X(x_dis, ic0), 0, KT, -zh, zh)
    g.ara("MD_Trim", *X(x_orta, ic1), 0, KT, -zh, zh)
    g.ara("MD_Trim", *X(ic0, ic1), 0, KT, zh - ust, zh)
    g.ara("MD_Trim", *X(ic0, ic1), 0, KT, -zh, -zh + ust)
    zc0, zc1 = -zh + ust, zh - ust
    g.ara(cam, *X(ic0, ic1), 1.7, 2.3, zc0, zc1)
    orta = (ic0 + ic1) / 2.0
    g.ara("MD_Trim", *X(orta - 1.0, orta + 1.0), 0.8, 3.2, zc0, zc1)
    for k in (1, 2):
        zz = zc0 + (zc1 - zc0) * k / 3.0
        g.ara("MD_Trim", *X(ic0, ic1), 0.8, 3.2, zz - 1.0, zz + 1.0)
    kx = x_orta + s * 2.0                # kol birlesme dikmesinde, oda yuzunde
    g.ara("MD_Brass", kx - 1.2, kx + 1.2, -3.2, 0.0, -6, 6)
    g.yaz(ad)

def tahta(ad):
    """Pencere onune cakili 3 tahta (oda yuzunden disari 3.5 cm). Yerel eksenler pencereyle ayni."""
    g = Ag()
    kal = (-5.8, -2.4)
    for z, egim, uzun, kay in ((-40.0, 3.5, 134.0, 2.0), (4.0, -4.5, 138.0, -3.0), (46.0, 2.5, 132.0, 1.0)):
        g.kutu("MD_Planks", (kay, (kal[0] + kal[1]) / 2.0, z), (uzun, kal[1] - kal[0], 17.0), pitch=egim)
        for sx in (-1, 1):
            g.kutu("MD_Rust", (kay + sx * (uzun / 2.0 - 8.0), kal[0] - 0.5, z + sx * egim * 0.3), (3.0, 1.2, 3.0))
    g.yaz(ad)

ns["DOSEME"]["PN_Perde"] = 100.0


def perde_panel(g, xa, xb, z0, z1, faz=0.0):
    """Kivrimli perde paneli: dar dikey seritler, y'de sinus ofseti (oda yuzunden 11-15 cm iceri, -Y = oda)."""
    n = max(2, int(round(abs(xb - xa) / 3.6)))
    w = (xb - xa) / n
    for i in range(n):
        x0 = xa + i * w
        oy = 2.0 * math.sin(i * 2.0 * math.pi / 5.0 + faz)
        g.ara("PN_Perde", x0, x0 + w + 0.4, -14.5 + oy, -12.5 + oy, z0, z1)


def perde_cubuk(g, xa, xb, z):
    g.silindir("MD_Trim", (xa, -12.5, z), (xb, -12.5, z), 1.3, 1.3, 8)
    for xf in (xa, xb):
        if abs(xf) > 1.0:
            g.ara("MD_Trim", xf - 2.2, xf + 2.2, -15, -10, z - 2.2, z + 2.2)


PZ0, PZ1, PZR = -138.0, 96.0, 100.0   # perde alt/ust, cubuk z (pencere merkezine gore)


def perde_yan(ad, sol):
    g = Ag()
    s = -1.0 if sol else 1.0
    perde_panel(g, *sorted((s * 58.0, s * 94.0)), PZ0, PZ1, 0.0 if sol else 1.7)
    perde_cubuk(g, *sorted((s * 102.0, 0.0)), PZR)
    g.yaz(ad)


def perde_kapali(ad):
    g = Ag()
    perde_panel(g, -72.0, -0.8, PZ0, PZ1, 0.0)
    perde_panel(g, 0.8, 72.0, PZ0, PZ1, 1.7)
    perde_cubuk(g, -102.0, 102.0, PZR)
    g.yaz(ad)


perde_yan("SM_Perde_Sol", True)
perde_yan("SM_Perde_Sag", False)
perde_kapali("SM_Perde_Kapali")

kasa("SM_Pencere_Kasa")
kanat("SM_Pencere_door_01", True)
kanat("SM_Pencere_door_02", False)
kasa("SM_PencereSabit_Kasa")
kanat("SM_PencereSabit_Kanat_A", True)
kanat("SM_PencereSabit_Kanat_B", False)
tahta("SM_Pencere_Tahta")
print("PENCERE KIT BITTI")
