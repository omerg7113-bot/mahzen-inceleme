"""Islaklik/duvar gorsel olcumu: PNG'lerden luma, patlama, Laplacian varyansi ve SPEKULER PARLAK piksel orani.
    py Tools/mahzen_master/islak_duvar_olcum.py --onek C:/Users/<sen>/AppData/Local/Temp/iz        (iz_*.png)
    py Tools/mahzen_master/islak_duvar_olcum.py kare1.png kare2.png
Gereken: numpy + Pillow (editor DISINDA normal Python).
Speküler parlak piksel: luma > ESIK_PARLAK ve kendi 15x15 komsuluk ortalamasindan en az FARK_PARLAK fazla (yaygin aydinlik degil, ISILTI/yansima).
Hedef: ort luma 25-35/255, patlama (luma>245) < %2, islak bolgede speküler oran kuru bolgeye gore belirgin yuksek.
Yontem docs/GORSEL_TESHIS.md ile ayni (Rec.709 luma, Laplacian varyansi)."""
import glob
import sys

import numpy as np
from PIL import Image

# ---- sabitler ---------------------------------------------------------------------------------------------
PATLAMA_ESIGI = 245
ESIK_PARLAK = 150
FARK_PARLAK = 60
HEDEF_LUMA = (25.0, 35.0)
HEDEF_PATLAMA_MAX = 0.02
# -----------------------------------------------------------------------------------------------------------


def kutu_ort(a, k=15):
    p = k // 2
    ap = np.pad(a, p, mode='edge')
    c = ap.cumsum(0).cumsum(1)
    c = np.pad(c, ((1, 0), (1, 0)))
    h, w = a.shape
    s = c[k:k + h, k:k + w] - c[:h, k:k + w] - c[k:k + h, :w] + c[:h, :w]
    return s / (k * k)


def olc(yol):
    a = np.asarray(Image.open(yol).convert('RGB'), dtype=np.float64)
    luma = 0.2126 * a[..., 0] + 0.7152 * a[..., 1] + 0.0722 * a[..., 2]
    lap = luma[1:-1, 1:-1] * 4 - luma[:-2, 1:-1] - luma[2:, 1:-1] - luma[1:-1, :-2] - luma[1:-1, 2:]
    yerel = kutu_ort(luma)
    parlak = (luma > ESIK_PARLAK) & (luma - yerel > FARK_PARLAK)
    return {'luma': float(luma.mean()), 'patlama': float((luma > PATLAMA_ESIGI).mean()),
            'lapvar': float(lap.var()), 'speküler': float(parlak.mean())}


def main(argv):
    dosyalar = sorted(glob.glob(argv[1] + '_*.png')) if len(argv) >= 2 and argv[0] == '--onek' else argv
    if not dosyalar:
        print('dosya yok')
        return 1
    top = {}
    for d in dosyalar:
        s = olc(d)
        for k, v in s.items():
            top[k] = top.get(k, 0.0) + v
        print('%-50s luma %6.2f  patlama %5.2f%%  lapvar %8.1f  speküler %6.3f%%' % (d[-50:], s['luma'], s['patlama'] * 100, s['lapvar'], s['speküler'] * 100))
    n = len(dosyalar)
    o = {k: v / n for k, v in top.items()}
    print('ORTALAMA (%d kare): luma %.2f  patlama %.2f%%  lapvar %.1f  speküler %.3f%%' % (n, o['luma'], o['patlama'] * 100, o['lapvar'], o['speküler'] * 100))
    ok = HEDEF_LUMA[0] <= o['luma'] <= HEDEF_LUMA[1] and o['patlama'] < HEDEF_PATLAMA_MAX
    print('HEDEF: %s' % ('TUTTU' if ok else 'tutmadi'))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
