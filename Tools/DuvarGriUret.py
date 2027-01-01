"""Prosedurel kahverengi duzensiz tas-tugla duvar (kayik bag, yuvarlak kenar, koyu derz, kok agi, liken).
Kullanim: py -I Tools/DuvarTasUret.py <cikti_klasoru>
Cikti: T_DuvarGri_{diff,nor_gl,rough,ao,disp}.png  (2048x2048, dongulenebilir)
"""
import sys, os
import numpy as np
from PIL import Image, ImageFilter

N = 2048
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
rng = np.random.default_rng(5)


def blur(x, r):
    return np.asarray(Image.fromarray((x * 255).clip(0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)), dtype=np.float32) / 255.0


def tnoise(beta, seed, n=N):
    r = np.random.default_rng(seed)
    f = np.fft.fft2(r.standard_normal((n, n)))
    fy = np.fft.fftfreq(n)[:, None]; fx = np.fft.fftfreq(n)[None, :]
    k = np.sqrt(fx * fx + fy * fy); k[0, 0] = 1.0
    x = np.real(np.fft.ifft2(f / k ** beta)); x = (x - x.mean()) / x.std()
    return x.astype(np.float32)


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


# ---- yerlesim: 10 satir, duzensiz yukseklik/genislik, kayik bag ----
R = 10
hh = rng.uniform(0.80, 1.25, R); hh = hh / hh.sum() * N
y_edges = np.r_[0, np.cumsum(hh)]
rows = []
for i in range(R):
    n = int(rng.integers(3, 6))
    w = rng.uniform(0.55, 1.6, n); w = w / w.sum() * N
    rows.append((np.r_[0, np.cumsum(w)], float(rng.uniform(0, N))))

yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
WA = 8.0   # kenar duzensizligi (px)
wx = WA * tnoise(1.7, 61); wy = WA * tnoise(1.7, 62)
yw = (yy + wy) % N; xw = (xx + wx) % N
row = np.clip(np.searchsorted(y_edges, yw.ravel(), side='right') - 1, 0, R - 1).reshape(N, N)
dy = np.minimum(yw - y_edges[row], y_edges[row + 1] - yw)
dx = np.zeros((N, N), np.float32)
sid = np.zeros((N, N), np.int32)
for i in range(R):
    m = row == i
    edges, off = rows[i]
    xs = (xw[m] - off) % N
    idx = np.clip(np.searchsorted(edges, xs, side='right') - 1, 0, len(edges) - 2)
    dx[m] = np.minimum(xs - edges[idx], edges[idx + 1] - xs)
    sid[m] = i * 100 + idx
d = np.minimum(dx, dy) + 5.0 * tnoise(1.2, 63)   # tas ic mesafesi (px)

# ---- yukseklik: yuvarlak kenar + derz ----
sh = rng.uniform(-0.05, 0.08, 10 * 100 + 20).astype(np.float32)
stone_h = sh[sid]
hgt = smooth(2.0, 16.0, d) ** 0.7
hgt = hgt * (0.78 + 0.22 * np.clip(0.5 + 0.35 * tnoise(1.0, 64), 0, 1)) + stone_h
hgt = hgt * 0.95 + 0.012 * tnoise(1.3, 65)
joint = 1.0 - smooth(3.0, 13.0, d)                     # 1 = derz (koyu cukur)

# ---- kok agi: ince kivrimli cizgiler (ridge), kumeler halinde ----
rn = tnoise(1.35, 71)
ridge = np.exp(-(rn / 0.12) ** 2)
rn2 = tnoise(1.6, 72)
ridge = np.maximum(ridge, 0.8 * np.exp(-(rn2 / 0.10) ** 2))
cluster = smooth(-0.7, 0.5, tnoise(2.2, 73))
roots = np.clip(ridge * cluster, 0, 1)
roots = blur(roots, 0.6) * 0.0
roots *= (1.0 - 0.85 * joint)

# ---- liken: acik gri-yesil benekler, tas ustunde ----
ln_ = tnoise(1.0, 81) + 0.7 * tnoise(0.5, 82)
liken = smooth(1.15, 1.8, ln_) * smooth(8.0, 22.0, d) * 0.0
mold = smooth(0.15, 1.1, tnoise(1.6, 201) + 0.55 * tnoise(0.9, 202) + 0.25 * tnoise(0.5, 203))
efl = smooth(1.0, 1.9, tnoise(1.1, 204)) * smooth(3, 18, d)

# ---- renk ----
tone = rng.uniform(0.62, 1.30, 10 * 100 + 20).astype(np.float32)[sid]
hue = rng.uniform(-0.06, 0.06, 10 * 100 + 20).astype(np.float32)[sid]
base = np.stack([np.full_like(hue, 0.50)] * 3, -1)
mott = (1.0 + 0.22 * tnoise(2.0, 91) + 0.14 * tnoise(1.0, 92) + 0.12 * tnoise(0.5, 93))[..., None]
col = base * tone[..., None] * mott
col = col * (0.70 + 0.45 * hgt[..., None])
col = col * (1.0 - 0.80 * joint[..., None]) + np.array([0.03, 0.025, 0.02]) * joint[..., None]
col = col * (1.0 - 0.45 * roots[..., None]) + np.array([0.52, 0.36, 0.24]) * 0.85 * roots[..., None]
col = col * (1.0 - 0.7 * liken[..., None]) + np.array([0.50, 0.52, 0.40]) * 0.7 * liken[..., None]
col = col * (1.0 - 0.82 * mold[..., None]) + 0.18 * efl[..., None]
col = col.clip(0, 1)

hgt = (hgt - 0.0 * joint + 0.03 * roots).clip(0, 1)
hgt = blur(hgt, 0.9)


def grad(x):
    return (np.roll(x, -1, 1) - np.roll(x, 1, 1)) * 0.5, (np.roll(x, -1, 0) - np.roll(x, 1, 0)) * 0.5


gx, gy = grad(hgt)
S = 3.6
nx, ny, nz = -gx * S, gy * S, np.ones_like(gx)
ln = np.sqrt(nx * nx + ny * ny + nz * nz)
nrm = np.stack([nx / ln, ny / ln, nz / ln], -1) * 0.5 + 0.5
rough = (0.80 + 0.10 * tnoise(1.0, 95) + 0.1 * joint - 0.12 * roots).clip(0.45, 1.0)
ao = (1.0 - 0.85 * joint - 0.30 * (1.0 - smooth(0, 30, d))).clip(0.15, 1.0)


def save(x, name, gray=False):
    arr = (x.clip(0, 1) * 255 + 0.5).astype(np.uint8)
    Image.fromarray(arr, 'L' if gray else 'RGB').save(os.path.join(out, name))


save(col, 'T_DuvarGri_diff.png')
save(nrm, 'T_DuvarGri_nor_gl.png')
save(rough, 'T_DuvarGri_rough.png', True)
save(ao, 'T_DuvarGri_ao.png', True)
save(hgt, 'T_DuvarGri_disp.png', True)
print('tamam', out)
