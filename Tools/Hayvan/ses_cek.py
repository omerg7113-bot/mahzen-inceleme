"""freesound.org'dan yalniz CC0 kayitlari indirir (giris gerektirmeyen HQ onizleme mp3'leri).
python ses_cek.py <hedef_klasor> <ad> <adet> <min_sn> <max_sn> "<arama>" """
import html
import os
import re
import subprocess
import sys
import urllib.parse

hedef, ad, adet, mins, maxs, ara = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5]), sys.argv[6]
os.makedirs(hedef, exist_ok=True)
url = "https://freesound.org/search/?q=%s&f=%s" % (urllib.parse.quote(ara),
      urllib.parse.quote('license:"Creative Commons 0" duration:[%d TO %d]' % (max(0, int(mins)), int(maxs) + 1)))
sayfa = subprocess.run(["curl", "-s", "-m", "60", "-L", "-A", "asset-fetch/1.0", url], capture_output=True).stdout.decode("utf-8", "ignore")
bulunan, gorulen = [], set()
for blok in re.split(r'(?=<div[^>]+class="bw-player")', sayfa)[1:]:
    bas = blok[:2500]
    mp3 = re.search(r'data-mp3="([^"]+)"', bas)
    sure = re.search(r'data-duration="([^"]+)"', bas)
    baslik = re.search(r'data-title="([^"]*)"', bas)
    if not mp3 or not sure:
        continue
    s = float(sure.group(1).replace(",", "."))
    u = mp3.group(1).replace("-lq.mp3", "-hq.mp3")
    if u in gorulen or not (mins <= s <= maxs) or not u.startswith("https://cdn.freesound.org/"):
        continue
    gorulen.add(u)
    bulunan.append((u, s, html.unescape(baslik.group(1)) if baslik else ""))
    if len(bulunan) >= adet:
        break
for i, (u, s, b) in enumerate(bulunan):
    d = os.path.join(hedef, "%s_%d.mp3" % (ad, i))
    subprocess.run(["curl", "-s", "-f", "-m", "90", "-A", "asset-fetch/1.0", "-o", d, u])
    print(ad, i, round(s, 1), b[:60], os.path.getsize(d) if os.path.exists(d) else "YOK", u)
    with open(os.path.join(hedef, "LISANS.txt"), "a", encoding="utf-8") as f:
        f.write("%s_%d.mp3 | CC0 | %s | %s\n" % (ad, i, b, u))
print(ad, "bulunan", len(bulunan))
