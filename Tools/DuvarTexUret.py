"""Indirilen duvar gorselinden (2118.jpg) dongulenebilir PBR haritalari uretir.
Kullanim: py -I Tools/DuvarTexUret.py <girdi.jpg> <cikti_klasoru>
Cikti: T_DuvarIndirilen_{diff,nor_gl,rough,ao,disp}.png (2048x2048)
"""
import sys, os
import numpy as np
from PIL import Image, ImageFilter

N = 2048
src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
im = Image.open(src).convert('RGB').resize((N, N), Image.LANCZOS)
a = np.asarray(im, dtype=np.float32) / 255.0


def blur(x, r):
    if x.ndim == 2:
        return np.asarray(Image.fromarray((x * 255).clip(0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)), dtype=np.float32) / 255.0
    return np.stack([blur(x[..., i], r) for i in range(x.shape[-1])], -1)


# 1) aydinlatma/vinyet duzlestirme (yalniz parlaklik, renk korunur)
luma = a @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
low = blur(luma, 260)
gain = (luma.mean() / np.maximum(low, 0.02)) ** 0.85
a = (a * gain[..., None]).clip(0, 1)
# hafif doygunluk azaltma (%30)
l2 = (a @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32))[..., None]
a = (l2 + (a - l2) * 0.70).clip(0, 1)


# 2) dongulenebilir yap: yarim kaydirma + kosinus pencere ile capraz karisim
def seamless(x):
    h, w = x.shape[:2]
    for ax in (1, 0):
        n = x.shape[ax]
        t = np.abs(np.linspace(-1, 1, n))
        m = np.clip(1.0 - t ** 3, 0, 1)
        sh = np.roll(x, n // 2, ax)
        shp = [1] * x.ndim; shp[ax] = n
        m = m.reshape(shp)
        x = x * m + sh * (1 - m)
    return x


a = seamless(a)
# vektor/posterize hissini azalt: hafif yumusat + ince tanecik (tileable 1/f gurultu) ekle
a = blur(a, 1.6)
rng = np.random.default_rng(7)
def tnoise(beta, seed):
    r = np.random.default_rng(seed)
    f = np.fft.fft2(r.standard_normal((N, N)))
    fy = np.fft.fftfreq(N)[:, None]; fx = np.fft.fftfreq(N)[None, :]
    k = np.sqrt(fx * fx + fy * fy); k[0, 0] = 1.0
    x = np.real(np.fft.ifft2(f / k ** beta)); x = (x - x.mean()) / x.std()
    return x.astype(np.float32)
DET = 0.55 * tnoise(0.9, 1) + 0.45 * tnoise(1.6, 2)
a = (a * (1.0 + 0.16 * DET[..., None])).clip(0, 1)
_ml = float((a @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)).mean())
a = (a * (0.32 / max(_ml, 1e-3))).clip(0, 1)
diff = a
luma = diff @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)

# 3) yukseklik: parlaklik + derz cukurlari (koyu cizgiler asagida)
hgt = blur(luma, 2.2)
hgt = (hgt - hgt.min()) / max(1e-6, hgt.max() - hgt.min())
cav = np.clip(blur(luma, 14) - luma, 0, 1)
hgt = np.clip(hgt * 0.7 + 0.2 - cav * 1.6 + DET * 0.035, 0, 1)
hgt = (hgt - hgt.min()) / max(1e-6, hgt.max() - hgt.min())

# 4) normal (OpenGL, +Y yukari): sobel, kenarlar sarilmis
def grad(x):
    gx = (np.roll(x, -1, 1) - np.roll(x, 1, 1)) * 0.5
    gy = (np.roll(x, -1, 0) - np.roll(x, 1, 0)) * 0.5
    return gx, gy


gx, gy = grad(blur(hgt, 0.8))
S = 2.6
nx, ny, nz = -gx * S, gy * S, np.ones_like(gx)  # gy: goruntu y asagi -> OpenGL icin isaret ters
ln = np.sqrt(nx * nx + ny * ny + nz * nz)
nrm = np.stack([nx / ln, ny / ln, nz / ln], -1) * 0.5 + 0.5

# 5) pürüzlülük (0.55-0.95) ve AO
rough = (0.95 - 0.40 * (hgt ** 1.2)).clip(0.55, 0.95)
ao = (1.0 - np.clip(blur(luma, 10) - luma, 0, 1) * 2.2 - (1 - hgt) * 0.18).clip(0.25, 1.0)


def save(x, name, gray=False):
    arr = (x.clip(0, 1) * 255 + 0.5).astype(np.uint8)
    Image.fromarray(arr, 'L' if gray else 'RGB').save(os.path.join(out, name))


save(diff, 'T_DuvarIndirilen_diff.png')
save(nrm, 'T_DuvarIndirilen_nor_gl.png')
save(rough, 'T_DuvarIndirilen_rough.png', True)
save(ao, 'T_DuvarIndirilen_ao.png', True)
save(hgt, 'T_DuvarIndirilen_disp.png', True)
print('tamam', out)
