"""Oyun kaydinda jumpscare pencerelerini ates (turuncu piksel) oranindan bulur.
Kullanim: python pencere.py <video> <cikti.json>
Cikti: [[ilk_kare, son_kare], ...]  (puan.py 3. arguman olarak alir)
"""
import sys, json
import cv2
import numpy as np

cap = cv2.VideoCapture(sys.argv[1])
fps = cap.get(cv2.CAP_PROP_FPS)
oran = []
while True:
    ok, img = cap.read()
    if not ok:
        break
    hsv = cv2.cvtColor(cv2.resize(img, (320, 180)), cv2.COLOR_BGR2HSV)
    m = (hsv[..., 0] >= 5) & (hsv[..., 0] <= 22) & (hsv[..., 1] > 120) & (hsv[..., 2] > 150)
    oran.append(float(m.mean()))
ates = [o > 0.01 for o in oran]
pen, bas = [], None
for i, a in enumerate(ates + [False]):
    if a and bas is None: bas = i
    if not a and bas is not None:
        if pen and bas - pen[-1][1] < fps * 0.5: pen[-1][1] = i - 1
        else: pen.append([bas, i - 1])
        bas = None
pen = [p for p in pen if p[1] - p[0] > fps * 0.5]
json.dump(pen, open(sys.argv[2], "w"))
for a, b in pen:
    print("jumpscare %.1f - %.1f sn (%d kare)" % (a / fps, b / fps, b - a + 1))
