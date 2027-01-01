"""Cubuk figur on izleme: py -3 onizleme.py <klip> [kare_sayisi]  -> SourceAssets/BebekAnim/onizleme_<klip>.png
Ust satir yan gorunum (ileri = saga), alt satir on gorunum. Kirmizi = sag, mavi = sol, beyaz = omurga/bas."""
import sys, zlib, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bebek_anim_lib as L

HUCRE_W, HUCRE_H, OL = 230, int(os.environ.get('HUCRE_H', 250)), float(os.environ.get('OL', 1.35))
CIKIS = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'SourceAssets', 'BebekAnim')

def png(yol, w, h, px):
    raw = b''.join(b'\x00' + bytes(px[y*w*3:(y+1)*w*3]) for y in range(h))
    def blok(t, d): c = struct.pack('>I', len(d)) + t + d; return c + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(yol, 'wb').write(b'\x89PNG\r\n\x1a\n' + blok(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + blok(b'IDAT', zlib.compress(raw)) + blok(b'IEND', b''))

def cizgi(px, W, H, x0, y0, x1, y1, renk, kal=1):
    n = int(max(abs(x1-x0), abs(y1-y0))) + 1
    for i in range(n + 1):
        x = x0 + (x1-x0) * i / n; y = y0 + (y1-y0) * i / n
        for dx in range(-kal+1, kal):
            for dy in range(-kal+1, kal):
                a, b = int(x)+dx, int(y)+dy
                if 0 <= a < W and 0 <= b < H:
                    k = (b*W + a) * 3; px[k:k+3] = bytes(renk)

def renk(b):
    if b.endswith('_r'): return (235, 70, 60)
    if b.endswith('_l'): return (70, 130, 240)
    return (235, 235, 235)

def main():
    ad = sys.argv[1]; n = int(sys.argv[2]) if len(sys.argv) > 2 else 8
    import importlib
    modul = importlib.import_module(os.environ.get('ANIM_MODUL', 'bebek_anim_lib'))
    klip = modul.KLIPLER[ad]; kareler, dunya = L.klip_ornekle(klip)
    idx = [round(i * (len(dunya)-1) / (n-1)) for i in range(n)]
    W, H = HUCRE_W * n, HUCRE_H * 2
    px = bytearray([24]) * (W*H*3)
    for c, fi in enumerate(idx):
        gt = dunya[fi]
        for sat in (0, 1):
            ox, oy = c*HUCRE_W + HUCRE_W/2, sat*HUCRE_H + HUCRE_H - 16
            f = (lambda p: (ox + p[1]*OL, oy - p[2]*OL)) if sat == 0 else (lambda p: (ox + p[0]*OL, oy - p[2]*OL))
            cizgi(px, W, H, c*HUCRE_W+4, oy, c*HUCRE_W+HUCRE_W-4, oy, (80, 80, 80))
            for b in L.SIRA:
                par = L.EBV[b]
                if not par or par == 'root' and b != 'pelvis': continue
                if b in L.BOZUK or 'correctiveRoot' in b or b.startswith(('ik_', 'weapon', 'interaction', 'center_of')): continue
                if par.startswith(('ik_', 'interaction', 'center_of')): continue
                a1, a2 = f(gt[par]), f(gt[b])
                kal = 2 if not any(s in b for s in ('thumb', 'index', 'middle', 'ring', 'pinky')) else 1
                cizgi(px, W, H, a1[0], a1[1], a2[0], a2[1], renk(b), kal)
    out = os.path.join(CIKIS, f'onizleme_{ad}.png'); png(out, W, H, px)
    print(out, 'kareler', [round(i / L.FPS, 2) for i in idx])
main()
