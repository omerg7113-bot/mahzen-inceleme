# Poly Haven (CC0) modellerini 1k glTF olarak Saved/Karakol/ph/<ad>/ icine indirir; boyut+md5 denetler
import json,os,sys,hashlib,urllib.request,concurrent.futures as cf
K='Saved/Karakol/ph'; UA={'User-Agent':'asset-fetch/1.0'}
AD='''covered_car old_tyre rusted_wheel_rim_01 metal_tool_chest drill_press_01 bench_vice_01 portable_welding_cart tire_pump portable_generator
overhead_crane propane_tank small_lpg_tank chemistry_set bunsen_burner industrial_microscope vintage_microscope projector_screen Megaphone_01
football american_football baseball_01 baseball_bat Ukulele_01 bolt_action_rifle_7_62 bolt_cutters_01 metal_detector medical_tape
electric_stove modern_wooden_cabinet ceiling_fan decorative_book_set_01 hanging_picture_frame_01 retro_multimeter sledgehammer_01 handsaw_wood pipe_wrench
combination_wrench circuit_board portable_searchlight cement_bag modular_airduct_rectangular_01 folding_wooden_stool GothicCabinet_01 chinese_screen_panels signal_flashlight'''.split()
d=json.load(open(K+'/liste.json',encoding='utf-8')); var=set(json.load(open('Saved/Karakol/ph_var.json'))) if os.path.exists('Saved/Karakol/ph_var.json') else set()
def al(url): return urllib.request.urlopen(urllib.request.Request(url,headers=UA),timeout=40).read()
def bir(a):
    try:
        f=json.loads(al('https://api.polyhaven.com/files/'+a))['gltf']['1k']['gltf']; L=[(a+'.gltf',f['url'],f['size'],f['md5'])]+[(k,v['url'],v['size'],v['md5']) for k,v in f['include'].items()]; t=0
        for ad,url,sz,md in L:
            p=os.path.normpath(os.path.join(K,a,ad))
            assert p.startswith(os.path.normpath(os.path.join(K,a))) and url.startswith('https://dl.polyhaven.org/')
            if os.path.exists(p) and os.path.getsize(p)==sz: t+=sz; continue
            b=al(url); assert hashlib.md5(b).hexdigest()==md,'md5 '+ad
            os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'wb').write(b); t+=sz
        return a,'tamam',round(t/1e6,1),d[a].get('dimensions')
    except Exception as e: return a,'HATA',str(e)[:90],None
AD=[a for a in AD if a in d]
with cf.ThreadPoolExecutor(8) as x: R=list(x.map(bir,AD))
json.dump(R,open(K+'/sonuc.json','w')); print(sum(r[1]=='tamam' for r in R),'/',len(R),'MB',sum(r[2] for r in R if r[1]=='tamam')); print([r for r in R if r[1]!='tamam'])
