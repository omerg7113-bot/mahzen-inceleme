"""Gorsel olcum: HighResShot PNG'lerinden luma, beyaza patlayan piksel orani, Laplacian varyansi.
Kullanim (editor DISINDA, numpy + Pillow ile):
    py Tools/Koridor/gorsel_olcum.py kare1.png kare2.png ...
    py Tools/Koridor/gorsel_olcum.py --onek C:/Users/<sen>/AppData/Local/Temp/on   (on_*.png hepsini olcer)
Cikti: dosya basina ve ORTALAMA satiri. Hedef: ort luma 25-35/255, patlayan piksel (luma>245) < %2.
Yontem docs/GORSEL_TESHIS.md ile ayni (Rec.709 luma, Laplacian varyansi). Tools/GorselOlcum.py'nin sade surumu.
"""
import glob
import sys

import numpy as np
from PIL import Image

# ---- sabitler (dosya basi) ---------------------------------------------------------------------------------
PATLAMA_ESIGI = 245        # luma > bu: "beyaza patlayan piksel"
KARANLIK_ESIGI = 10        # luma < bu: "siyah" piksel
HEDEF_LUMA = (25.0, 35.0)
HEDEF_PATLAMA_MAX = 0.02
# -----------------------------------------------------------------------------------------------------------


def olc(yol):
    a = np.asarray(Image.open(yol).convert('RGB'), dtype=np.float64)
    luma = 0.2126 * a[..., 0] + 0.7152 * a[..., 1] + 0.0722 * a[..., 2]
    g = luma
    lap = g[1:-1, 1:-1] * 4 - g[:-2, 1:-1] - g[2:, 1:-1] - g[1:-1, :-2] - g[1:-1, 2:]
    return {
        'luma': float(luma.mean()),
        'patlama': float((luma > PATLAMA_ESIGI).mean()),
        'siyah': float((luma < KARANLIK_ESIGI).mean()),
        'lapvar': float(lap.var()),
    }


def main(argv):
    dosyalar = []
    if len(argv) >= 2 and argv[0] == '--onek':
        dosyalar = sorted(glob.glob(argv[1] + '_*.png'))
    else:
        dosyalar = argv
    if not dosyalar:
        print('dosya yok')
        return 1
    toplam = {'luma': 0.0, 'patlama': 0.0, 'siyah': 0.0, 'lapvar': 0.0}
    for d in dosyalar:
        s = olc(d)
        for k in toplam:
            toplam[k] += s[k]
        print('%-60s luma %6.2f  patlama %5.2f%%  siyah %5.1f%%  lapvar %8.1f' % (d[-60:], s['luma'], s['patlama'] * 100, s['siyah'] * 100, s['lapvar']))
    n = len(dosyalar)
    ort = {k: v / n for k, v in toplam.items()}
    print('ORTALAMA (%d kare): luma %.2f  patlama %.2f%%  siyah %.1f%%  lapvar %.1f' % (n, ort['luma'], ort['patlama'] * 100, ort['siyah'] * 100, ort['lapvar']))
    ok = HEDEF_LUMA[0] <= ort['luma'] <= HEDEF_LUMA[1] and ort['patlama'] < HEDEF_PATLAMA_MAX
    print('HEDEF (luma %.0f-%.0f, patlama < %%%.0f): %s' % (HEDEF_LUMA[0], HEDEF_LUMA[1], HEDEF_PATLAMA_MAX * 100, 'TUTTU' if ok else 'tutmadi'))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
