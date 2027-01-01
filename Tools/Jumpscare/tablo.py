"""olcum.json (MediaPipe) + elle okunan kareler -> C++ GYsKareler tablosu (kare 150-240)."""
import json, sys
d = json.load(open(sys.argv[1]))
K = {k["i"]: k for k in d["kareler"] if k["bulundu"]}
BAS, SON = 150, 240
GUVENSIZ = {77, 130, 221}  # yanlis yakalama / cok bulanik

# elle (kare izgarasindan) okunan, MediaPipe'in yakalayamadigi kareler: u, v, gen, roll2d, yaw
ELLE = {
    150: (0.60, 0.35, 0.95, 0, 0), 154: (0.45, 0.45, 0.85, -10, 0),
    163: (0.22, 0.45, 0.95, -30, -20), 164: (0.20, 0.45, 0.95, -30, -20), 165: (0.25, 0.45, 0.95, -25, -15),
    167: (0.62, 0.40, 0.80, 20, 0), 172: (0.35, 0.35, 0.80, -5, -5), 173: (0.30, 0.40, 0.80, -15, -5),
    178: (0.45, 0.30, 0.80, 0, 0), 182: (0.45, 0.35, 0.85, 5, 0), 185: (0.42, 0.30, 0.85, -5, -10),
    193: (0.40, 0.30, 0.75, -10, -5), 195: (0.35, 0.38, 0.75, -15, -10),
    196: (0.33, 0.42, 0.85, -25, -25), 197: (0.28, 0.50, 0.95, -35, -40), 198: (0.25, 0.52, 1.00, -35, -40),
    199: (0.25, 0.55, 1.10, -30, -30), 200: (0.40, 0.55, 1.10, -15, -15), 201: (0.60, 0.45, 1.00, 15, 10),
    203: (0.72, 0.30, 0.80, 30, 5), 204: (0.72, 0.28, 0.80, 38, 5), 205: (0.72, 0.28, 0.78, 42, 5), 206: (0.70, 0.27, 0.76, 46, 5),
    215: (0.50, 0.47, 0.72, 2, 5), 216: (0.48, 0.45, 0.72, 0, 3),
    217: (0.55, 0.40, 0.80, 10, 0), 218: (0.55, 0.45, 0.85, 40, 20), 219: (0.50, 0.55, 0.85, 75, 30),
    220: (0.50, 0.58, 0.85, 85, 30), 221: (0.50, 0.50, 0.85, 45, 15), 222: (0.45, 0.42, 0.78, 15, 0),
    225: (0.72, 0.38, 0.85, 25, 0), 226: (0.75, 0.36, 0.88, 28, 0), 228: (0.55, 0.40, 0.80, 0, -5),
    230: (0.35, 0.42, 0.78, -10, -5), 234: (0.20, 0.50, 0.90, -25, -20), 235: (0.12, 0.55, 0.90, -30, -30),
    236: (0.12, 0.55, 0.90, -30, -30), 237: (0.30, 0.45, 0.85, -15, -15), 238: (0.42, 0.40, 0.85, 0, 0),
    239: (0.58, 0.35, 0.88, 18, 3),
}
# cene (0 = en kapali, 1 = sonuna kadar acik): kareler tek tek bakilarak (MediaPipe genis agzi olcemiyor)
def cene(i):
    tablo = [(150, 153, 1), (154, 154, .9), (155, 156, .7), (157, 158, .55), (159, 160, 1), (161, 162, .8),
             (163, 164, .9), (165, 166, .8), (167, 168, .7), (169, 170, .5), (171, 172, .9), (173, 173, .7),
             (174, 180, .6), (181, 181, .45), (182, 188, 1), (189, 189, .9), (190, 190, .6), (191, 192, .8),
             (193, 207, 1), (208, 210, .8), (211, 216, .9), (217, 217, .8), (218, 221, .9), (222, 223, .8),
             (224, 224, .9), (225, 226, 1), (227, 228, .9), (229, 231, .8), (232, 232, .85), (233, 234, 1),
             (235, 237, .9), (238, 238, .7), (239, 240, .9)]
    for a, b, v in tablo:
        if a <= i <= b: return v
    return .9

nokta = {}
for i in range(BAS, SON + 1):
    if i in ELLE:
        u, v, g, r, y = ELLE[i]; nokta[i] = dict(u=u, v=v - 0.08, g=g, r=r, y=y, p=None)
    elif i in K and i not in GUVENSIZ:
        k = K[i]; nokta[i] = dict(u=k["u"], v=(k["gozS"][1] + k["gozR"][1]) / 2, g=k["gen"], r=k["roll2d"], y=k["yaw"], p=k["pitch"])

def ara(i, alan):
    if i in nokta and nokta[i][alan] is not None: return nokta[i][alan]
    ons = [j for j in range(i - 1, BAS - 1, -1) if j in nokta and nokta[j][alan] is not None]
    son = [j for j in range(i + 1, SON + 1) if j in nokta and nokta[j][alan] is not None]
    if ons and son:
        a, b = ons[0], son[0]; t = (i - a) / (b - a)
        return nokta[a][alan] * (1 - t) + nokta[b][alan] * t
    return nokta[(ons or son)[0]][alan]

pler = [nokta[i]["p"] for i in nokta if nokta[i]["p"] is not None]
p0 = sum(pler) / len(pler)
satirlar = []
for i in range(BAS, SON + 1):
    kaynak = "elle" if i in ELLE else ("olcum" if i in nokta else "ara")
    u, v, g, r, y = (ara(i, a) for a in "ugryv"[:0] or ("u", "v", "g", "r", "y"))
    p = ara(i, "p") - p0
    s = g * 0.45  # eski tablo olcegi (~0.40 = normal)
    satirlar.append("\t{%.3ff, %.3ff, %.3ff, %6.1ff, %6.1ff, %5.1ff, %.2ff},   // %d %s"
                    % (u, v, s, r, y, p, cene(i), i, kaynak))
print("struct FYsKare { float U, V, S, Roll, Yaw, Pitch, Jaw; };   // Pitch: + = bas one egik (olcum ortalamasina gore)")
print("// 11.12: Devour referansi kare 150-240 (29.5 fps, 3.08 sn), MediaPipe yuz agi + elle okuma; cene elle.")
print("static const FYsKare GYsKareler[] = {")
print("\n".join(satirlar))
print("};")
print("olcum %d elle %d ara %d" % (sum(1 for x in satirlar if "olcum" in x), sum(1 for x in satirlar if "elle" in x), sum(1 for x in satirlar if " ara" in x)), file=sys.stderr)
