"""Parlak beyaz gozlerden olcum + puan (yuz tanima modeli bizim jumpscare'de calismiyor).
Kullanim: python goz_puan.py <ref_video> <oyun_video> <oyun_pencere.json> <oyun_kirpim x,y,w,h> [cizim_klasoru]
Referans: kare 150-240, kirpim 0,470,608,610.
Her karede: dusuk doygunluklu, cok parlak lekeler -> en buyuk iki leke (makul aralik) = gozler.
  u, v  : iki gozun orta noktasi (kirpim genisligi/yuksekligi orani)
  ara   : gozler arasi / kirpim genisligi (yuz buyuklugu)
  roll  : goz hattinin acisi (derece, + = sag goz asagida)
Puan (0-100): konum %50, boyut %25, egim %25; kapsama = gozun bulundugu kare orani; hareket = goz hizi benzerligi.
"""
import sys, json, math, os
import cv2
import numpy as np

def gozler(img):
    h, w = img.shape[:2]
    k = cv2.resize(img, (300, int(300 * h / w)))
    hsv = cv2.cvtColor(k, cv2.COLOR_BGR2HSV)
    m = ((hsv[..., 2] > 215) & (hsv[..., 1] < 70)).astype(np.uint8)
    H, W = m.shape
    m[: int(H * 0.07)] = 0                                 # ust yazi (TikTok basligi)
    m[int(H * 0.78):] = 0                                  # alt yazi (oyun gorev metni)
    m[int(H * 0.50):int(H * 0.78), int(W * 0.80):] = 0     # TikTok logosu / kullanici adi
    n, lab, st, cen = cv2.connectedComponentsWithStats(m)
    lek = [(st[i, cv2.CC_STAT_AREA], cen[i]) for i in range(1, n) if 25 <= st[i, cv2.CC_STAT_AREA] <= 9000]
    lek.sort(key=lambda x: -x[0])
    lek = lek[:4]
    en = None
    for a in range(len(lek)):
        for b in range(a + 1, len(lek)):
            (sa, ca), (sb, cb) = lek[a], lek[b]
            d = math.hypot(*(ca - cb)) / k.shape[1]
            oran = min(sa, sb) / max(sa, sb)
            aci = math.degrees(math.atan2(cb[1] - ca[1], cb[0] - ca[0]))
            if ca[0] > cb[0]: aci = math.degrees(math.atan2(ca[1] - cb[1], ca[0] - cb[0]))
            if 0.08 < d < 0.75 and oran > 0.2 and abs(aci) < 70:
                skor = (sa + sb) * oran
                if en is None or skor > en[0]:
                    sol, sag = (ca, cb) if ca[0] < cb[0] else (cb, ca)
                    en = (skor, dict(u=float((sol[0] + sag[0]) / 2 / k.shape[1]), v=float((sol[1] + sag[1]) / 2 / k.shape[0]),
                                     ara=float(d), roll=float(aci), sol=sol.tolist(), sag=sag.tolist()))
    return en[1] if en else None

def olc(video, kir, kareler, ciz=None, etiket=""):
    cap = cv2.VideoCapture(video)
    fps = cap.get(cv2.CAP_PROP_FPS)
    x, y, w, h = kir
    out, i, ks = {}, 0, set(kareler)
    son = max(ks)
    while i <= son:
        ok, img = cap.read()
        if not ok: break
        if i in ks:
            kes = img[y:y + h, x:x + w]
            g = gozler(kes)
            out[i] = g
            if ciz and g:
                s = kes.shape[1] / 300
                for p in (g["sol"], g["sag"]):
                    cv2.circle(kes, (int(p[0] * s), int(p[1] * s)), 12, (0, 255, 0), 3)
            if ciz:
                cv2.imwrite(os.path.join(ciz, "%s%04d.png" % (etiket, i)), cv2.resize(kes, (200, int(200 * kes.shape[0] / kes.shape[1]))))
        i += 1
    return fps, out

ref_v, oyun_v, pen_yol, kir = sys.argv[1], sys.argv[2], sys.argv[3], [int(a) for a in sys.argv[4].split(",")]
ciz = sys.argv[5] if len(sys.argv) > 5 else None
if ciz: os.makedirs(ciz, exist_ok=True)
# Referans: ten de cok parlak oldugu icin parlaklikla goz ayrilamiyor -> MediaPipe olcumu (olcum.json, gorsel dogrulandi).
_ro = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "olcum.json")))
rfps = _ro["fps"]
R = {}
for k in _ro["kareler"]:
    if 150 <= k["i"] <= 240 and k["bulundu"] and k["i"] != 221:
        R[k["i"]] = dict(u=(k["gozS"][0] + k["gozR"][0]) / 2, v=(k["gozS"][1] + k["gozR"][1]) / 2, ara=k["gozArasi"], roll=k["roll2d"])
pen = json.load(open(pen_yol))
ofps, O = olc(oyun_v, kir, [i for a, b in pen for i in range(a, b + 1)], ciz, "o")

def hizlar(D, fps):
    ks = sorted(D)
    return [math.hypot(D[b]["u"] - D[a]["u"], D[b]["v"] - D[a]["v"]) * fps for a, b in zip(ks, ks[1:]) if b == a + 1 and D[a] and D[b]]

rb = sum(1 for g in R.values() if g)
rh = hizlar(R, rfps); rhiz = sum(rh) / max(1, len(rh))
print("referans: %d olculmus kare, goz hizi %.2f" % (rb, rhiz))
tum = []
for a, b in pen:
    en = None
    for kayma in [x / 10 for x in range(-10, 16)]:
        t0 = a / ofps + kayma
        p, top = [], 0
        for ri in range(150, 241):
            r = R.get(ri)
            if not r: continue
            top += 1
            o = O.get(round((t0 + (ri - 150) / rfps) * ofps))
            if not o: continue
            konum = max(0.0, 1 - math.hypot(r["u"] - o["u"], r["v"] - o["v"]) / 0.40)
            boyut = max(0.0, 1 - abs(math.log(o["ara"] / r["ara"])) / math.log(2.5))
            egim = max(0.0, 1 - abs(r["roll"] - o["roll"]) / 60.0)
            p.append((konum, boyut, egim))
        if not p: continue
        ort = [sum(q[j] for q in p) / len(p) for j in range(3)]
        kaps = len(p) / top
        eslesme = 0.5 * ort[0] + 0.25 * ort[1] + 0.25 * ort[2]
        if en is None or eslesme * kaps > en[0]: en = (eslesme * kaps, kayma, ort, kaps, eslesme)
    oh = hizlar({i: O.get(i) for i in range(a, b + 1)}, ofps); ohiz = sum(oh) / max(1, len(oh))
    hareket = max(0.0, 1 - abs(math.log(max(ohiz, 1e-3) / max(rhiz, 1e-3))) / math.log(4)) if oh else 0.0
    if not en:
        print("jumpscare %.1f sn: goz bulunamadi" % (a / ofps)); continue
    _, kayma, ort, kaps, esl = en
    genel = (esl * kaps) * 0.85 + hareket * 0.15
    tum.append((ort, kaps, hareket, esl, genel))
    print("jumpscare %.1f sn | konum %%%d boyut %%%d egim %%%d | kapsama %%%d | hareket %%%d (hiz %.2f) | eslesen karelerde %%%d | GENEL %%%d"
          % (a / ofps, ort[0] * 100, ort[1] * 100, ort[2] * 100, kaps * 100, hareket * 100, ohiz, esl * 100, genel * 100))
def ozet(D, ad):
    g = [x for x in D.values() if x]
    if g: print("%s: goz orta noktasi u %.2f v %.2f | gozler arasi %.2f (kare genisligi orani)" % (ad, sum(x["u"] for x in g) / len(g), sum(x["v"] for x in g) / len(g), sum(x["ara"] for x in g) / len(g)))
ozet(R, "referans"); ozet(O, "oyun")
if tum:
    n = len(tum)
    print("ORTALAMA | konum %%%d boyut %%%d egim %%%d | kapsama %%%d | hareket %%%d | eslesen karelerde %%%d | GENEL %%%d" % tuple(
        [sum(t[0][j] for t in tum) / n * 100 for j in range(3)] + [sum(t[k] for t in tum) / n * 100 for k in (1, 2, 3, 4)]))
