# -*- coding: utf-8 -*-
"""Gorev etkilesim sesleri (saf python sentez, 44.1 kHz mono 16-bit). Cikti: SourceAssets/SesKutuphanesi/gorev/*.wav
Sonra gorev_ses_import.py ile /Game/Audio/Gorev'e alinir."""
import math, os, random, struct, wave

SR = 44100
rnd = random.Random(1911)
KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'SourceAssets', 'SesKutuphanesi', 'gorev')
os.makedirs(KOK, exist_ok=True)


def sure(s): return int(SR * s)


def kaydet(ad, ornek, tepe=0.8):
    m = max(1e-9, max(abs(x) for x in ornek))
    k = tepe / m
    w = wave.open(os.path.join(KOK, ad + '.wav'), 'wb')
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes(b''.join(struct.pack('<h', int(max(-1, min(1, x * k)) * 32767)) for x in ornek))
    w.close()
    print('yazildi', ad, round(len(ornek) / SR, 2), 's')


def zarf(i, n, a=0.01, r=0.2):
    t = i / SR; T = n / SR
    return min(1.0, t / max(a, 1e-6)) * min(1.0, (T - t) / max(r, 1e-6))


def gurultu(n): return [rnd.uniform(-1, 1) for _ in range(n)]


def alcak_gecir(x, fc):
    a = math.exp(-2 * math.pi * fc / SR); y = 0.0; o = []
    for v in x:
        y = (1 - a) * v + a * y; o.append(y)
    return o


def yuksek_gecir(x, fc):
    l = alcak_gecir(x, fc); return [a - b for a, b in zip(x, l)]


def bant(x, f1, f2): return alcak_gecir(yuksek_gecir(x, f1), f2)


# --- tus bip: 1.4 kHz, kisa
def bip(f=1400, s=0.07, hacim=1.0):
    n = sure(s)
    return [math.sin(2 * math.pi * f * i / SR) * math.exp(-i / SR * 38) * hacim for i in range(n)]

kaydet('tus_bip', bip(1500, 0.09))
kaydet('tus_dogru', bip(1000, 0.12) + [0.0] * sure(0.04) + bip(1500, 0.12) + [0.0] * sure(0.04) + bip(2000, 0.26))
yanlis = []
for _ in range(2):
    n = sure(0.16)
    yanlis += [(1 if math.sin(2 * math.pi * 150 * i / SR) > 0 else -1) * 0.6 * zarf(i, n, 0.005, 0.04) + 0.4 * math.sin(2 * math.pi * 110 * i / SR) * zarf(i, n, 0.005, 0.04) for i in range(n)] + [0.0] * sure(0.05)
kaydet('tus_yanlis', yanlis)

# --- kagit hisirtisi
n = sure(0.9)
g = bant(gurultu(n), 1800, 7500)
kaydet('kagit', [g[i] * (0.35 + 0.65 * abs(math.sin(i / SR * 17 + 1.3 * math.sin(i / SR * 5)))) * zarf(i, n, 0.03, 0.25) * (0.5 + 0.5 * rnd.random() ** 3) for i in range(n)])

# --- vana gicirtisi
n = sure(1.3)
ses = []
ph = 0.0
for i in range(n):
    t = i / SR
    f = 650 + 520 * (t / 1.3) + 40 * math.sin(t * 38)
    ph += 2 * math.pi * f / SR
    ses.append((math.sin(ph) * 0.55 + 0.25 * math.sin(2.01 * ph) + 0.1 * math.sin(3.02 * ph)) * zarf(i, n, 0.12, 0.3) * (0.7 + 0.3 * math.sin(t * 22)))
gur = bant(gurultu(n), 900, 3500)
kaydet('vana_gicirti', [s + 0.12 * g * zarf(i, n, 0.1, 0.3) for i, (s, g) in enumerate(zip(ses, gur))])

# --- ip gicirtisi (kuru, alcak)
n = sure(1.1)
ph = 0.0; o = []
for i in range(n):
    t = i / SR
    f = 95 + 25 * math.sin(t * 5.3) + 20 * (t / 1.1)
    ph += 2 * math.pi * f / SR
    saw = 2 * ((ph / (2 * math.pi)) % 1.0) - 1
    o.append(saw * (0.5 + 0.5 * abs(math.sin(t * 31))) * zarf(i, n, 0.15, 0.25))
o = alcak_gecir(o, 900)
kaydet('ip_gicirti', [x + 0.15 * y for x, y in zip(o, bant(gurultu(n), 300, 1500))])

# --- bez silme
n = sure(1.0)
g = gurultu(n); out = []
for i in range(n):
    t = i / SR
    out.append(g[i] * math.sin(math.pi * t / 1.0) ** 1.3 * (0.6 + 0.4 * math.sin(t * 9)))
kaydet('bez_silme', alcak_gecir(yuksek_gecir(out, 700), 4500))

# --- yerlestirme / tok darbe
n = sure(0.35)
kaydet('yerlestir', [(math.sin(2 * math.pi * (140 - 60 * i / n) * i / SR) * math.exp(-i / SR * 16) + 0.5 * gurultu(1)[0] * math.exp(-i / SR * 110)) for i in range(n)])

# --- kaset takma: klik + hizli donus + tape hiss
n = sure(1.6)
hiss = bant(gurultu(n), 3000, 9000)
o = []
for i in range(n):
    t = i / SR
    klik = math.exp(-t * 90) * 0.9 if t < 0.12 else 0.0
    klik2 = math.exp(-(t - 0.35) * 70) * 0.7 if 0.35 <= t < 0.5 else 0.0
    donus = math.sin(2 * math.pi * (60 + 30 * math.sin(t * 8)) * t) * 0.18 * zarf(i, n, 0.3, 0.3)
    o.append(rnd.uniform(-1, 1) * klik + rnd.uniform(-1, 1) * klik2 + donus + hiss[i] * 0.16 * zarf(i, n, 0.4, 0.4))
kaydet('kaset_takma', o)

# --- gramofon: plak cizirtisi + muzik kutusu melodisi
n = sure(4.0)
notalar = [523.25, 659.25, 783.99, 659.25, 587.33, 698.46, 880.0, 698.46]
o = [0.0] * n
for k, f in enumerate(notalar):
    b = sure(0.45 * k + 0.1)
    for j in range(sure(0.5)):
        if b + j < n:
            t = j / SR
            o[b + j] += (math.sin(2 * math.pi * f * t) + 0.3 * math.sin(2 * math.pi * f * 2 * t)) * math.exp(-t * 5) * 0.5
tik = [0.0] * n
for _ in range(120):
    p = rnd.randrange(n - 200)
    a = rnd.uniform(0.3, 1.0) * 0.8
    for j in range(80):
        tik[p + j] += a * math.exp(-j / 12) * rnd.uniform(-1, 1)
gur = bant(gurultu(n), 1000, 6000)
kaydet('gramofon', [o[i] + tik[i] * 0.6 + gur[i] * 0.07 for i in range(n)])

# --- su akisi
n = sure(2.0)
g = bant(gurultu(n), 400, 4500)
kaydet('su_akisi', [g[i] * (0.6 + 0.4 * math.sin(i / SR * 13 + 3 * math.sin(i / SR * 3))) * zarf(i, n, 0.2, 0.4) for i in range(n)])

# --- gizli yazi beliriyor: yumusak yukselen cingirak
n = sure(1.6)
o = [0.0] * n
for k, f in enumerate([880, 1318.5, 1760, 2637]):
    b = sure(0.18 * k)
    for j in range(sure(1.0)):
        if b + j < n:
            t = j / SR
            o[b + j] += math.sin(2 * math.pi * f * t) * math.exp(-t * 4.5) * 0.35 / (1 + k * 0.3)
kaydet('gizli_belirme', alcak_gecir(o, 7000), 0.55)

# --- guvenlik kasasi acilma: iki metal klik + agir mandal
n = sure(1.0)
o = [0.0] * n
for t0, a in ((0.0, 1.0), (0.18, 0.8), (0.5, 1.2)):
    b = sure(t0)
    for j in range(sure(0.2)):
        if b + j < n:
            t = j / SR
            o[b + j] += (rnd.uniform(-1, 1) * 0.6 + math.sin(2 * math.pi * 2300 * t) * 0.5) * math.exp(-t * 55) * a
kaydet('kasa_mandal', alcak_gecir(o, 6000))
