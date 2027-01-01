"""Referans (Devour, kare 150-240) ile oyun kaydini kare kare karsilastirip yuzdesel benzerlik puani verir.
Kullanim: python puan.py <referans olcum.json> <oyun olcum.json>
Ikisi de olc.py ciktisi. Oyunda yuz bulunan kare kumeleri jumpscare sayilir (aralarinda >= 1 sn bosluk).
Her jumpscare referansa en iyi zaman kaymasi (-0.5..+1.5 sn) ile hizalanir, sonra puanlanir.
Puanlar (her kare 0-100):
  konum   : goz hattinin ekrandaki yeri, hata 0 -> 100, kare genisliginin %40'i -> 0
  boyut   : yuz genisligi orani, ayni -> 100, 2.5 kat fark -> 0
  egim    : bas yana yatmasi (roll), ayni -> 100, 60 derece fark -> 0
  hareket : kareden kareye yuz kaymasi hizinin benzerligi (sallanma siddeti)
"""
import json, sys, math

def yukle(yol):
    d = json.load(open(yol))
    return d["fps"], {k["i"]: k for k in d["kareler"] if k["bulundu"]}

rfps, R = yukle(sys.argv[1])
ofps, O = yukle(sys.argv[2])
REF = {i: R[i] for i in range(150, 241) if i in R and i not in (221,)}

def goz(k):
    return ((k["gozS"][0] + k["gozR"][0]) / 2, (k["gozS"][1] + k["gozR"][1]) / 2)

def kare_puan(r, o):
    (ru, rv), (ou, ov) = goz(r), goz(o)
    konum = max(0.0, 1 - math.hypot(ru - ou, rv - ov) / 0.40)
    boyut = max(0.0, 1 - abs(math.log(max(o["gen"], 1e-3) / max(r["gen"], 1e-3))) / math.log(2.5))
    egim = max(0.0, 1 - abs(r["roll2d"] - o["roll2d"]) / 60.0)
    return konum, boyut, egim

# oyundaki jumpscare'ler: yuz bulunan karelerin kumeleri (yuz genisligi > 0.25 = yakin plan)
yakin = sorted(i for i, k in O.items() if k["gen"] > 0.25)
kumeler, cur = [], []
for i in yakin:
    if cur and i - cur[-1] > ofps:
        kumeler.append(cur); cur = []
    cur.append(i)
if cur: kumeler.append(cur)
kumeler = [c for c in kumeler if len(c) >= 5]
if len(sys.argv) > 3:  # pencere.py ciktisi: ates gorunen kare araliklari (yanlis yakalamalari eler)
    kumeler = [list(range(a, b + 1)) for a, b in json.load(open(sys.argv[3]))]

def hiz(D, i, fps):
    a, b = D.get(i), D.get(i + 1)
    if not a or not b: return None
    (au, av), (bu, bv) = goz(a), goz(b)
    return math.hypot(bu - au, bv - av) * fps  # kare genisligi / sn

sonuclar = []
for c in kumeler:
    en = None
    for kayma in [x / 10 for x in range(-5, 16)]:  # oyun baslangici = kumenin ilk karesi + kayma sn
        t0 = c[0] / ofps + kayma
        p = []
        for ri, r in REF.items():
            oi = round((t0 + (ri - 150) / rfps) * ofps)
            if oi in O: p.append(kare_puan(r, O[oi]))
        kapsama = len(p) / len(REF)
        if not p: continue
        ort = [sum(x[j] for x in p) / len(p) for j in range(3)]
        genel = (0.5 * ort[0] + 0.25 * ort[1] + 0.25 * ort[2]) * kapsama
        if en is None or genel > en[0]: en = (genel, kayma, ort, kapsama, len(p))
    if en: sonuclar.append((c, en))

rh = [h for i in REF if (h := hiz(R, i, rfps)) is not None]
print("referans: %d olculen kare, ort. kayma hizi %.2f kare-gen/sn" % (len(REF), sum(rh) / max(1, len(rh))))
for c, (genel, kayma, ort, kaps, n) in sonuclar:
    oh = [h for i in range(c[0], c[-1]) if (h := hiz(O, i, ofps)) is not None]
    ohiz = sum(oh) / max(1, len(oh))
    rhiz = sum(rh) / max(1, len(rh))
    hareket = max(0.0, 1 - abs(math.log(max(ohiz, 1e-3) / rhiz)) / math.log(4))
    print("jumpscare t=%.1f-%.1f sn | eslesen %d kare (kapsama %%%d) | konum %%%d boyut %%%d egim %%%d hareket %%%d | GENEL %%%d"
          % (c[0] / ofps, c[-1] / ofps, n, kaps * 100, ort[0] * 100, ort[1] * 100, ort[2] * 100, hareket * 100,
             (genel * 0.85 + hareket * 0.15) * 100))
