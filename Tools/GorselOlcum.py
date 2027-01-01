"""Gorsel olcum araci: PNG -> luma/renk istatistikleri.
Kullanim: py Tools/GorselOlcum.py kare1.png [kare2.png ...]
Luma = Rec.709 (0-255). Renk istatistikleri luma>25 pikseller icin.
"""
import sys
import numpy as np
from PIL import Image


def olc(yol, kirp=None):
    im = Image.open(yol).convert('RGB')
    if kirp:
        im = im.crop(kirp)
    a = np.asarray(im, dtype=np.float64)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma = 0.2126 * r + 0.7152 * g + 0.0722 * b
    s = {'ort_luma': luma.mean(), 'medyan': float(np.median(luma)), 'p90': float(np.percentile(luma, 90)), 'p99': float(np.percentile(luma, 99)),
         'oran_lt10': (luma < 10).mean(), 'oran_lt2': (luma < 2).mean(),
         'oran_gt200': (luma > 200).mean(), 'oran_gt245': (luma > 245).mean()}
    g = np.asarray(Image.fromarray(luma.astype(np.uint8)), dtype=np.float64)
    s['lap_var'] = float((g[1:-1, 1:-1] * 4 - g[:-2, 1:-1] - g[2:, 1:-1] - g[1:-1, :-2] - g[1:-1, 2:]).var())
    m = luma > 25
    s['oran_lit'] = m.mean()
    if m.sum() > 50:
        R, G, B = r[m].mean(), g[m].mean(), b[m].mean()
        s.update(R=R, G=G, B=B, R_B=R / max(B, 1e-6), G_B=G / max(B, 1e-6))
        mx = a[m].max(axis=-1)
        mn = a[m].min(axis=-1)
        sat = np.where(mx > 0, (mx - mn) / np.maximum(mx, 1e-6), 0)
        s['doygunluk'] = float(sat.mean())
        # hue: ortalama renkten (HSV derece)
        import colorsys
        h, _, _ = colorsys.rgb_to_hsv(R / 255, G / 255, B / 255)
        s['hue'] = h * 360
    # golge pikselleri (6-25)
    gm = (luma >= 6) & (luma <= 25)
    if gm.sum() > 50:
        s['golge_RGB'] = (r[gm].mean(), g[gm].mean(), b[gm].mean())
    return s


def yaz(yol, s):
    print(yol)
    for k, v in s.items():
        if isinstance(v, tuple):
            print('  %-10s (%.1f, %.1f, %.1f)' % (k, *v))
        else:
            print('  %-10s %.3f' % (k, v))


if __name__ == '__main__':
    for p in sys.argv[1:]:
        yaz(p, olc(p))
