"""Prosedurel catlak beton duvar (koyu turkuaz-gri) PBR haritalari, dongulenebilir 2048x2048.
Kullanim: py -I Tools/DuvarCatlakUret.py <cikti_klasoru>
Cikti: T_DuvarCatlak_{diff,nor_gl,rough,ao,disp}.png
"""
import sys, os
import numpy as np
from PIL import Image, ImageFilter

N = 2048
out = sys.argv[1]
os.makedirs(out, exist_ok=True)


def blur(x, r):
    return np.asarray(Image.fromarray((x * 255).clip(0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)), dtype=np.float32) / 255.0


def tnoise(beta, seed, ay=1.0, n=N):
    r = np.random.default_rng(seed)
    f = np.fft.fft2(r.standard_normal((n, n)))
    fy = np.fft.fftfreq(n)[:, None] * ay
    fx = np.fft.fftfreq(n)[None, :]
    k = np.sqrt(fx * fx + fy * fy); k[0, 0] = 1.0
    x = np.real(np.fft.ifft2(f / k ** beta)); x = (x - x.mean()) / x.std()
    return x.astype(np.float32)


def voronoi_edge(npts, seed, n=1024, warp=None):
    r = np.random.default_rng(seed)
    pts = r.random((npts, 2)) * n
    yy, xx = np.mgrid[0:n, 0:n].astype(np.float32)
    if warp is not None:
        xx = (xx + warp[0]) % n; yy = (yy + warp[1]) % n
    d1 = np.full((n, n), 1e9, np.float32); d2 = np.full((n, n), 1e9, np.float32)
    for dx in (-n, 0, n):
        for dy in (-n, 0, n):
            for (px, py) in pts:
                d = np.hypot(xx - (px + dx), yy - (py + dy))
                m = d < d1
                d2 = np.where(m, d1, np.minimum(d2, d))
                d1 = np.where(m, d, d1)
    return d2 - d1  # kenarlarda ~0


# --- beton govde: sulu leke (dikey akinti), benek, ince tanecik ---
leke = 0.55 * tnoise(2.2, 11) + 0.35 * tnoise(1.2, 12, ay=0.12) + 0.25 * tnoise(1.0, 13)
tane = 0.6 * tnoise(0.8, 14) + 0.4 * tnoise(0.3, 15)
luma = (0.40 + 0.075 * leke + 0.035 * tane).clip(0.08, 0.9)

# --- catlaklar: iki olcek, tileable, sinir gurultuyle oynatilmis ---
W = 1024
wx = 38 * np.asarray(Image.fromarray(tnoise(2.0, 21)).resize((W, W), Image.BICUBIC))
wy = 38 * np.asarray(Image.fromarray(tnoise(2.0, 22)).resize((W, W), Image.BICUBIC))
E1 = voronoi_edge(34, 31, W, (wx, wy))     # buyuk catlaklar
E2 = voronoi_edge(130, 32, W, (wx * 0.4, wy * 0.4))  # ince ikincil
up = lambda e: np.asarray(Image.fromarray(e).resize((N, N), Image.BICUBIC), dtype=np.float32)
E1 = up(E1) * 2.0; E2 = up(E2) * 2.0          # 2048 piksel biriminde
jag = tnoise(0.6, 41)
var = (0.5 + 0.5 * np.clip(tnoise(2.5, 42) * 0.5 + 0.5, 0, 1))  # catlak kalinligi degisimi
w1 = (2.4 + 3.2 * var) + 1.1 * jag
w2 = (0.9 + 1.0 * var) + 0.5 * jag
C1 = np.clip(1.0 - E1 / np.maximum(w1, 0.6), 0, 1)
C2 = np.clip(1.0 - E2 / np.maximum(w2, 0.4), 0, 1) * np.clip(tnoise(1.8, 43) * 0.7 + 0.1, 0, 1)  # ikincil kesikli
C = np.clip(C1 + 0.8 * C2, 0, 1)
C = blur(C, 0.7)
halo = blur(C, 6.0)                              # catlak cevresi koyulasma / nem

# --- renk: koyu turkuaz-gri ---
tint = np.array([0.62, 0.82, 0.78], dtype=np.float32)
col = luma[..., None] * tint[None, None, :] * 1.15
col = col * (1.0 - 0.28 * halo[..., None])
col = col * (1.0 - 0.88 * C[..., None])
col = col.clip(0, 1)

# --- yukseklik / normal / pürüzlülük / AO ---
hgt = (0.72 + 0.05 * tane + 0.05 * leke - 0.62 * C - 0.08 * halo).clip(0, 1)
hgt = blur(hgt, 0.8)


def grad(x):
    return (np.roll(x, -1, 1) - np.roll(x, 1, 1)) * 0.5, (np.roll(x, -1, 0) - np.roll(x, 1, 0)) * 0.5


gx, gy = grad(hgt)
S = 9.0
nx, ny, nz = -gx * S, gy * S, np.ones_like(gx)
ln = np.sqrt(nx * nx + ny * ny + nz * nz)
nrm = np.stack([nx / ln, ny / ln, nz / ln], -1) * 0.5 + 0.5
rough = (0.78 + 0.10 * tane - 0.12 * np.clip(leke, -1, 1) * 0.3 + 0.15 * C).clip(0.5, 1.0)
ao = (1.0 - 0.85 * C - 0.25 * halo).clip(0.15, 1.0)


def save(x, name, gray=False):
    arr = (x.clip(0, 1) * 255 + 0.5).astype(np.uint8)
    Image.fromarray(arr, 'L' if gray else 'RGB').save(os.path.join(out, name))


save(col, 'T_DuvarCatlak_diff.png')
save(nrm, 'T_DuvarCatlak_nor_gl.png')
save(rough, 'T_DuvarCatlak_rough.png', True)
save(ao, 'T_DuvarCatlak_ao.png', True)
save(hgt, 'T_DuvarCatlak_disp.png', True)
print('tamam', out)
