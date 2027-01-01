# Poly Haven (CC0) modellerini 1k glTF olarak Saved/Karakol/ph/<ad>/ icine indirir; boyut+md5 denetler
import json,os,sys,hashlib,urllib.request,concurrent.futures as cf
K='Saved/Karakol/ph'; UA={'User-Agent':'asset-fetch/1.0'}
AD='''modular_industrial_pipes_01 modular_pipes modular_pipes_plastic_01 modular_airduct_circular_01 modular_chainlink_fence rollershutter_door rollershutter_window_01 utility_box_01 utility_box_02
security_camera_02 service_pistol BarberShopChair_01 old_drill_press old_military_compressor plastic_monobloc_chair_01 plastic_jerrycan drain_cleaner exterior_aircon_unit ladder_sectioned_01 industrial_pipe_lamp flood_lights
spray_paint_bottles spray_paint_bottles_02 rusted_hacksaw adjustable_wrench pliers screwdriver screwdrivers_02 wooden_hammer_01 cross_pein_hammer vintage_lighter vintage_pocket_watch vintage_hand_drill vintage_binocular binoculars cigarette_case
standing_picture_frame_02 sofa_02 modern_arm_chair_01 portable_cassette_player horse_statue_01 lion_head large_iron_gate garden_hose_wall_mounted_01 water_manhole_cover rusted_wheel_rim_02 Drill_01 brass_blowtorch propane_torch garden_gloves_01
measuring_tape_01 trowel_01 chinese_chandelier chinese_armchair chinese_console_table chinese_tea_table decorative_book_set_01 pastic_torch_6v lubricant_spray picke_dirty_01 tongue_groove_pliers ratchet_wrench fishermans_hat carved_wooden_elephant modular_street_seating bark_debris_01 dry_branches_medium_01 gate_latch_01 wooden_hammer_01'''.split()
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
AD=[a for a in dict.fromkeys(AD) if a in d]
with cf.ThreadPoolExecutor(8) as x: R=list(x.map(bir,AD))
json.dump(R,open(K+'/sonuc2.json','w')); print(sum(r[1]=='tamam' for r in R),'/',len(R),'MB',sum(r[2] for r in R if r[1]=='tamam')); print([r for r in R if r[1]!='tamam'])
