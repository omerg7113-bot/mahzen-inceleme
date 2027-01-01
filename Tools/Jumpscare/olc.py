"""Referans videodaki yuzu her karede olcer (MediaPipe FaceLandmarker).
Kullanim: python olc.py <video> <model> <cikti_klasoru>
"""
import sys, json, math, os
import cv2
import numpy as np
import mediapipe as mp
from mediapipe.tasks import python as mpt
from mediapipe.tasks.python import vision

video, model, cik = sys.argv[1], sys.argv[2], sys.argv[3]
# istege bagli kirpim: x y w h (verilmezse eski TikTok kirpimi: ust 470 satir atilir)
KX, KY, KW, KH = (int(a) for a in sys.argv[4:8]) if len(sys.argv) >= 8 else (0, 470, 0, 0)
RESIM = len(sys.argv) < 9 or sys.argv[8] != "0"
os.makedirs(cik, exist_ok=True)
Y0 = KY

opt = vision.FaceLandmarkerOptions(
    base_options=mpt.BaseOptions(model_asset_path=model),
    running_mode=vision.RunningMode.VIDEO,
    num_faces=1,
    min_face_detection_confidence=0.2,
    min_face_presence_confidence=0.2,
    min_tracking_confidence=0.2,
    output_face_blendshapes=True,
    output_facial_transformation_matrixes=True,
)
lm = vision.FaceLandmarker.create_from_options(opt)

cap = cv2.VideoCapture(video)
fps = cap.get(cv2.CAP_PROP_FPS)
kareler = []
i = 0
while True:
    ok, img = cap.read()
    if not ok:
        break
    kes = img[KY:KY + KH, KX:KX + KW] if KW else img[KY:, :]
    h, w = kes.shape[:2]
    rgb = cv2.cvtColor(kes, cv2.COLOR_BGR2RGB)
    r = lm.detect_for_video(mp.Image(image_format=mp.ImageFormat.SRGB, data=rgb), int(i * 1000 / fps))
    k = {"i": i, "t": round(i / fps, 3), "bulundu": False}
    if r.face_landmarks:
        p = np.array([[q.x, q.y, q.z] for q in r.face_landmarks[0]])
        xs, ys = p[:, 0], p[:, 1]
        # temel noktalar (MediaPipe 468 ag)
        gozS = p[[33, 133, 159, 145]].mean(0)   # goruntude sol goz
        gozR = p[[362, 263, 386, 374]].mean(0)
        agiz = p[[13, 14, 78, 308]].mean(0)
        ust, alt = p[13], p[14]
        alin, cene = p[10], p[152]
        yuzY = np.linalg.norm((cene - alin)[:2] * [w, h])
        agizAc = np.linalg.norm((alt - ust)[:2] * [w, h]) / max(yuzY, 1e-6)
        rollR = math.degrees(math.atan2((gozR[1] - gozS[1]) * h, (gozR[0] - gozS[0]) * w))
        bs = {c.category_name: round(c.score, 3) for c in r.face_blendshapes[0]} if r.face_blendshapes else {}
        M = np.array(r.facial_transformation_matrixes[0]) if r.facial_transformation_matrixes else None
        yaw = pitch = roll = None
        if M is not None:
            R = M[:3, :3]
            pitch = math.degrees(math.atan2(R[2, 1], R[2, 2]))
            yaw = math.degrees(math.asin(-max(-1, min(1, R[2, 0]))))
            roll = math.degrees(math.atan2(R[1, 0], R[0, 0]))
        k.update({
            "bulundu": True,
            "u": round(float((xs.min() + xs.max()) / 2), 4),        # yuz merkezi, kirpimda 0-1
            "v": round(float((ys.min() + ys.max()) / 2), 4),
            "gen": round(float(xs.max() - xs.min()), 4),             # yuz genisligi / kirpim genisligi
            "yuk": round(float(ys.max() - ys.min()), 4),
            "gozArasi": round(float(np.linalg.norm((gozR - gozS)[:2] * [w, h]) / w), 4),
            "gozS": [round(float(gozS[0]), 4), round(float(gozS[1]), 4)],
            "gozR": [round(float(gozR[0]), 4), round(float(gozR[1]), 4)],
            "agiz": [round(float(agiz[0]), 4), round(float(agiz[1]), 4)],
            "agizAc": round(float(agizAc), 4),
            "jawOpen": bs.get("jawOpen"),
            "gozKirpS": bs.get("eyeBlinkLeft"), "gozKirpR": bs.get("eyeBlinkRight"),
            "gozAcikS": bs.get("eyeWideLeft"), "gozAcikR": bs.get("eyeWideRight"),
            "yaw": None if yaw is None else round(yaw, 1),
            "pitch": None if pitch is None else round(pitch, 1),
            "roll": None if roll is None else round(roll, 1),
            "roll2d": round(rollR, 1),
        })
        # dogrulama icin cizim
        for idx in (33, 133, 362, 263, 13, 14, 10, 152, 1):
            cv2.circle(kes, (int(p[idx, 0] * w), int(p[idx, 1] * h)), 3, (0, 255, 0), -1)
    cv2.putText(kes, str(i), (5, 25), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 255), 2)
    if RESIM: cv2.imwrite(os.path.join(cik, "k%03d.png" % i), cv2.resize(kes, (w // 2, h // 2)))
    kareler.append(k)
    i += 1

json.dump({"fps": fps, "kirpimY0": Y0, "kareler": kareler}, open(os.path.join(cik, "olcum.json"), "w"), indent=1)
bul = [k for k in kareler if k["bulundu"]]
print("kare", len(kareler), "bulunan", len(bul), "fps", fps)
if bul:
    print("ilk", bul[0]["i"], "son", bul[-1]["i"])
