"""Jumpscare icin kirli dis (bas dokusu kopyasi) ve beyaz goz + bebek dokusu uretir (Devour referansi).
Kullanim: python doku_uret.py <bas.png> <goz.png> <cikti_klasoru>
"""
import sys, os
import cv2
import numpy as np

bas_yol, goz_yol, cik = sys.argv[1:4]
os.makedirs(cik, exist_ok=True)
rng = np.random.default_rng(7)

# ---------------- Disler ----------------
b = cv2.imread(bas_yol)
H, W = b.shape[:2]
y0, y1, x0, x1 = int(H * 0.57), int(H * 0.71), int(W * 0.26), int(W * 0.76)
k = b[y0:y1, x0:x1].astype(np.float32)
hsv = cv2.cvtColor(b[y0:y1, x0:x1], cv2.COLOR_BGR2HSV)
# dis: acik krem (parlak, az doygun, sari-turuncu ton). Dis eti/dudak: pembe-kahve (daha koyu) -> disari.
# krem/sari ton (pembe ten ve dis eti degil) + yalniz diş şeridi bandi (kirpimin y %33-%80, x %11-%91)
hh, ww = hsv.shape[:2]
bant = np.zeros((hh, ww), bool)
bant[int(hh * 0.33):int(hh * 0.80), int(ww * 0.11):int(ww * 0.91)] = True
dis = bant & (hsv[..., 2] > 140) & (hsv[..., 1] > 25) & (hsv[..., 1] < 140) & (hsv[..., 0] >= 11) & (hsv[..., 0] <= 35)
dis = cv2.morphologyEx(dis.astype(np.uint8), cv2.MORPH_CLOSE, np.ones((15, 15), np.uint8))
dis = cv2.morphologyEx(dis, cv2.MORPH_OPEN, np.ones((5, 5), np.uint8))
n, lab, st, _ = cv2.connectedComponentsWithStats(dis)
dis = np.isin(lab, [i for i in range(1, n) if st[i, cv2.CC_STAT_AREA] > 6000]).astype(np.float32)
yum = cv2.GaussianBlur(dis, (0, 0), 3)

lum = cv2.cvtColor(k.astype(np.uint8), cv2.COLOR_BGR2GRAY).astype(np.float32) / 255.0
gurultu = cv2.GaussianBlur(rng.random(lum.shape).astype(np.float32), (0, 0), 6)
gurultu = (gurultu - gurultu.min()) / (gurultu.max() - gurultu.min() + 1e-6)
kir = cv2.GaussianBlur(rng.random(lum.shape).astype(np.float32), (0, 0), 2.0)
kir = (kir - kir.min()) / (kir.max() - kir.min() + 1e-6)
# referans: koyu sari / hardal (BGR ~ 40,150,185), yer yer kahve
sari = np.array([38, 140, 175], np.float32)
kahve = np.array([25, 60, 95], np.float32)
renk = sari[None, None] * (0.55 + 0.45 * lum[..., None])
renk = renk * (1 - 0.55 * gurultu[..., None]) + kahve[None, None] * 0.55 * gurultu[..., None]
renk *= (0.75 + 0.35 * kir[..., None])
# dis aralari: x yonunde ~70 piksel aralikla koyu dikey cizgiler (hafif egri)
xs = np.arange(k.shape[1])[None, :].astype(np.float32)
ys = np.arange(k.shape[0])[:, None].astype(np.float32)
faz = (xs + 6 * np.sin(ys / 23.0)) / 72.0
ara = np.exp(-((faz - np.round(faz)) ** 2) / (2 * 0.06 ** 2))
renk *= (1 - 0.75 * ara[..., None])
# dis eti hatti kan: dis maskesinin kenari
kenar = np.clip(cv2.GaussianBlur(dis, (0, 0), 10) - cv2.GaussianBlur(dis, (0, 0), 3) * 0.6, 0, 1)
kan = np.array([20, 18, 110], np.float32)
renk = renk * (1 - 0.8 * kenar[..., None]) + kan[None, None] * 0.8 * kenar[..., None]
yeni = k * (1 - yum[..., None]) + renk * yum[..., None]
b2 = b.copy()
b2[y0:y1, x0:x1] = np.clip(yeni, 0, 255).astype(np.uint8)
cv2.imwrite(os.path.join(cik, "T_KizBas_DisKirli.png"), b2)
cv2.imwrite(os.path.join(cik, "_dis_onizle.png"), cv2.resize(np.vstack([b[y0:y1, x0:x1], b2[y0:y1, x0:x1]]), (1200, 2 * int(1200 * (y1 - y0) / (x1 - x0)))))
print("dis maskesi piksel", int(dis.sum()))

# ---------------- Goz ----------------
g = cv2.imread(goz_yol).astype(np.float32)
S = g.shape[0]
yy, xx = np.mgrid[0:S, 0:S].astype(np.float32)
r = np.hypot(xx - S / 2, yy - S / 2) / S
# goz aki: neredeyse duz beyaz, damarlar cok soluk
gri = cv2.cvtColor(g.astype(np.uint8), cv2.COLOR_BGR2GRAY).astype(np.float32)
ak = np.full_like(g, 248.0)
ak = ak * (0.93 + 0.07 * (gri[..., None] / 255.0))
IRIS, BEBEK = 0.072, 0.024
iris = np.clip((IRIS - r) / 0.004, 0, 1)
bebek = np.clip((BEBEK - r) / 0.003, 0, 1)
halka = np.exp(-((r - IRIS) ** 2) / (2 * 0.006 ** 2))
iris_renk = np.array([185, 188, 190], np.float32) * (0.94 + 0.06 * np.cos(np.arctan2(yy - S / 2, xx - S / 2) * 40)[..., None])
out = ak * (1 - iris[..., None]) + iris_renk * iris[..., None]
out = out * (1 - 0.55 * halka[..., None])
out = out * (1 - bebek[..., None]) + np.array([25, 25, 25], np.float32) * bebek[..., None]
cv2.imwrite(os.path.join(cik, "T_JsGozBebek.png"), np.clip(out, 0, 255).astype(np.uint8))
cv2.imwrite(os.path.join(cik, "_goz_onizle.png"), cv2.resize(np.clip(out, 0, 255).astype(np.uint8)[int(S * 0.35):int(S * 0.65), int(S * 0.35):int(S * 0.65)], (300, 300)))
print("tamam")
