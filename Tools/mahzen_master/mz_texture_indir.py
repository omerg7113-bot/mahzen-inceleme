"""CC0 PBR duvar dokusu indir + paketle + UE'ye aktar. Tekrarlanabilir, idempotent.

Iki asamali (editor icinde doku aktarimi editoru CokERTEBILIR; bu yuzden aktarim 3. tikte, ertelenmis calisir):
  1) EDITOR DISI (indirme + ORH paketleme; unreal gerekmez):
       "C:/Program Files/Epic Games/UE_5.6/Engine/Binaries/ThirdParty/Python3/Win64/python.exe" Tools/mahzen_master/mz_texture_indir.py
  2) EDITORDE (PIE kapali; aktarim):
       exec(open(PROJE + 'Tools/mahzen_master/mz_texture_indir.py', encoding='utf-8-sig').read())

Kaynak: yalnizca Poly Haven (CC0). API: https://api.polyhaven.com/files/<id>. Her set icin 2K jpg (diff, nor_gl, rough, ao, disp) ->
Saved/MahzenTexIndir/<id>/ ; ffmpeg ile ORH paketi (R=AO, G=Roughness, B=Height) ; UE'de /Game/Mahzen/DuvarTex/<Set>/T_Mahzen_Duvar_<Set>_{BC,N,ORH}.
Ayarlar: BC sRGB acik / TC_Default / VT kapali; N: TC_NormalMap, sRGB kapali (nor_gl OpenGL; M_Mahzen_Duvar HLSL'i tn.y=-tn.y ile cevirir);
ORH: TC_Masks sRGB kapali. Hepsi Texture Group World, MaxSize 2048. ffmpeg yoksa ORH atlanir. Var olan asset ATLANIR."""
import glob
import json
import os
import shutil
import subprocess
import traceback
import urllib.request

try:
    import unreal as u
except ImportError:      # editor disi
    u = None

# ---- SABITLER ---------------------------------------------------------------------------------------------
import sys
# GRUP: 'duvar' (varsayilan) ya da 'zemin'. Editorde exec oncesi GRUP='zemin' tanimla; editor disinde: python mz_texture_indir.py zemin
GRUP = globals().get('GRUP') or (sys.argv[1] if (u is None and len(sys.argv) > 1) else 'duvar')
SETLER = {
    'duvar': {   # UE adi: (Poly Haven id, rol)
        'CastleBrick07': ('castle_brick_07', 'yedek'),
        'CastleWallSlates': ('castle_wall_slates', 'ana'),
        'CastleWallVar': ('castle_wall_varriation', 'ikincil'),
    },
    'zemin': {
        'MonasteryStone': ('monastery_stone_floor', 'ana'),
        'SlateFloor02': ('slate_floor_02', 'ikincil'),
        'ConcreteWorn001': ('concrete_floor_worn_001', 'yedek'),
    },
}
ADAYLAR = SETLER[GRUP]
ON_AD = {'duvar': 'T_Mahzen_Duvar_', 'zemin': 'T_Mahzen_Zemin_'}[GRUP]
HARITALAR = {'diff': 'Diffuse', 'nor': 'nor_gl', 'rough': 'Rough', 'ao': 'AO', 'disp': 'Displacement'}
COZUNURLUK = '2k'
FORMAT = 'jpg'
UE_KOK = {'duvar': '/Game/Mahzen/DuvarTex/', 'zemin': '/Game/Mahzen/ZeminTex/'}[GRUP]
# -----------------------------------------------------------------------------------------------------------

if u:
    PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')
else:
    PROJE = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')).replace('\\', '/') + '/'
INDIR = PROJE + 'Saved/MahzenTexIndir/'

# Poly Haven genel istemci kimligi ister (varsayilan Python UA 403 verir)
_op = urllib.request.build_opener()
_op.addheaders = [('User-Agent', 'mahzen-texture-fetch/1.0')]
urllib.request.install_opener(_op)


def ffmpeg_bul():
    yol = shutil.which('ffmpeg')
    if yol:
        return yol
    for kok in (os.environ.get('LOCALAPPDATA', '') + '/Microsoft/WinGet/Packages', 'C:/Program Files/ffmpeg'):
        bulunan = glob.glob(kok + '/**/ffmpeg.exe', recursive=True)
        if bulunan:
            return bulunan[0]
    return None


def indir(pid):
    hedef = INDIR + pid + '/'
    os.makedirs(hedef, exist_ok=True)
    api = json.load(urllib.request.urlopen('https://api.polyhaven.com/files/' + pid, timeout=30))
    for kisa, anahtar in HARITALAR.items():
        dosya = hedef + kisa + '.' + FORMAT
        if os.path.exists(dosya) and os.path.getsize(dosya) > 10000:
            continue
        urllib.request.urlretrieve(api[anahtar][COZUNURLUK][FORMAT]['url'], dosya)
        print('indirildi', pid, kisa, os.path.getsize(dosya) // 1024, 'KB')
    bilgi = json.load(urllib.request.urlopen('https://api.polyhaven.com/info/' + pid, timeout=30))
    json.dump({'id': pid, 'ad': bilgi.get('name'), 'boyut_mm': bilgi.get('dimensions'), 'lisans': 'CC0 (Poly Haven)',
               'url': 'https://polyhaven.com/a/' + pid}, open(hedef + 'bilgi.json', 'w'), indent=1)
    return hedef


def orh_paketle(hedef, ff):
    cikti = hedef + 'orh.png'
    if os.path.exists(cikti):
        return cikti
    # R=AO, G=Rough, B=Height. gbrp duzleminde: plane0=G, plane1=B, plane2=R
    cmd = [ff, '-y', '-v', 'error', '-i', hedef + 'ao.jpg', '-i', hedef + 'rough.jpg', '-i', hedef + 'disp.jpg', '-filter_complex',
           '[0:v]scale=2048:2048,format=gray[a];[1:v]scale=2048:2048,format=gray[r];[2:v]scale=2048:2048,format=gray[h];[a][r][h]mergeplanes=0x102000:gbrp,format=rgb24', cikti]
    subprocess.run(cmd, check=True)
    return cikti


def hazirla():
    """indirme + ORH (unreal gerekmez)"""
    ff = ffmpeg_bul()
    if not ff:
        print('ATLANDI: ffmpeg yok, ORH paketlenmeyecek')
    for ue_ad, (pid, rol) in ADAYLAR.items():
        try:
            hedef = indir(pid)
            if ff:
                orh_paketle(hedef, ff)
            print('hazir:', ue_ad, '<-', pid, '(' + rol + ')')
        except Exception:
            print('HATA (indirme/paket):', ue_ad)
            traceback.print_exc()


def _ayarla(tex, tur):
    if not tex:
        return
    tex.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_WORLD)
    tex.set_editor_property('max_texture_size', 2048)
    tex.set_editor_property('virtual_texture_streaming', False)
    tex.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    if tur == 'BC':
        tex.set_editor_property('srgb', True)
        tex.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_DEFAULT)
    elif tur == 'N':
        tex.set_editor_property('srgb', False)
        tex.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_NORMALMAP)
    else:
        tex.set_editor_property('srgb', False)
        tex.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_MASKS)
    u.EditorAssetLibrary.save_loaded_asset(tex)


def _ice_aktar_hepsi():
    EAL = u.EditorAssetLibrary
    gorevler, ayar = [], []
    for ue_ad, (pid, rol) in ADAYLAR.items():
        hedef = INDIR + pid + '/'
        ad_on = ON_AD + ue_ad
        for kaynak, son, tur in (('diff.jpg', '_BC', 'BC'), ('nor.jpg', '_N', 'N'), ('orh.png', '_ORH', 'ORH')):
            if not os.path.exists(hedef + kaynak):
                print('ATLANDI (dosya yok):', hedef + kaynak)
                continue
            yol = UE_KOK + ue_ad + '/' + ad_on + son
            if EAL.does_asset_exist(yol):
                print('ATLANDI (var):', ad_on + son)
                ayar.append((yol, tur))
                continue
            t = u.AssetImportTask()
            t.set_editor_property('filename', hedef + kaynak)
            t.set_editor_property('destination_path', UE_KOK + ue_ad)
            t.set_editor_property('destination_name', ad_on + son)
            t.set_editor_property('replace_existing', True)
            t.set_editor_property('automated', True)
            t.set_editor_property('save', True)
            gorevler.append(t)
            ayar.append((yol, tur))
    if gorevler:
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(gorevler)
    for yol, tur in ayar:
        _ayarla(u.load_asset(yol), tur)
    print('aktarim bitti: %d yeni, %d ayarli' % (len(gorevler), len(ayar)))


_tik = {'n': 0, 'h': None}


def _tik_cb(dt):
    _tik['n'] += 1
    if _tik['n'] < 3:
        return
    u.unregister_slate_post_tick_callback(_tik['h'])
    try:
        _ice_aktar_hepsi()
    except Exception:
        traceback.print_exc()


def aktar_ertele():
    """editor icinde aktarimi 3. slate tikine erteler (TaskGraph RecursionGuard cokmesini onler)"""
    _tik['n'] = 0
    _tik['h'] = u.register_slate_post_tick_callback(_tik_cb)
    print('aktarim ertelendi (3. tik)')


if u is None:
    hazirla()
else:
    aktar_ertele()

