"""Oda ici mobilya listesi (saf veri; Unreal'siz de okunur). koy: (ad, model, x, y, z, yaw, olcek, carpisma, ton, devrik)
On yuz: yaw 0 -> +y, 180 -> -y, -90 -> +x, 90 -> -x."""
AH=(0.30,0.21,0.15); DERI=(0.62,0.42,0.32); BOY=(0.15,0.14,0.115)
def e(ad,model,x,y,z=0.3,yaw=0,olcek=1.0,carp=True,ton=None,dev=False): return dict(ad=ad,model=model,x=x,y=y,z=z,yaw=yaw,olcek=olcek,carp=carp,ton=ton,dev=dev)
def k(ad,model,x,y,z,yaw=0,ton=None,olcek=1.0): return e(ad,model,x,y,z,yaw,olcek,False,ton)   # kucuk, carpismasiz
PLAN2={
'1mutfak':dict(gizle=['Dk_Mut_Tost'],klon=[('Dk_Mut_W4_K_Bulasik','Dk_Mut_W0_K_AltKapi60',270)],koy=[
  e('S0','Mutfak/painted_wooden_chair_01',482,4238,yaw=112,ton=BOY),e('S3','Mutfak/painted_wooden_chair_01',222,4006,yaw=-90,ton=BOY),
  k('Guvec','Ev/brass_pot_01',-146,3873,87.5,30),k('Emaye','Ev/pot_enamel_01',-128,3800,87.5,75),k('Ibrik','Ev/jug_01',118,3690,91.5,40),e('Sepet','Ev/wicker_basket_01',420,4292,yaw=12,carp=False)]),
'2mutfak':dict(gizle=['Dk_Mut_Tost_2'],klon=[('Dk_Mut_W4_K_Bulasik_2','Dk_Mut_W0_K_AltKapi60_2',270)],koy=[
  e('S0','Mutfak/painted_wooden_chair_01',300,4084,yaw=170,ton=BOY),e('S1','Mutfak/painted_wooden_chair_01',265,4165,yaw=35,ton=BOY,dev=True),e('Tabure','Ev/wooden_stool_01',470,4300,yaw=20,ton=AH),
  k('Guvec','Ev/brass_pot_01',-146,3873,87.5,30),k('Kutu','Ev/can_rusted',120,3690,91.5,0,AH),k('Kutu2','Ev/can_rusted',210,4215,0.3,50,AH)]),
'1yatak':dict(gizle=['bed','Dekor_Yatak_Gozluk'],koy=[
  e('Yatak','Ev/GothicBed_01',2035,2717,yaw=-90,ton=AH),e('KomG','Ev/ClassicNightstand_01',1952,2610,yaw=-90,ton=AH),
  k('Lamba','Tapinak/vintage_oil_lamp',1960,2866,86.9),k('Foto','Ev/standing_picture_frame_01',1948,2602,74.5,-75),
  e('Sandik','Tapinak/treasure_chest',2172,2717,yaw=-90),e('Sifonyer','Ev/GothicCommode_01',2192,2296,yaw=0,ton=AH),k('Vazo','Ev/brass_vase_03',2160,2290,122),k('Foto2','Ev/standing_picture_frame_01',2215,2288,122,10)]),
'2yatak':dict(gizle=['bed2','Dekor_Yatak_Gozluk_2'],koy=[
  e('Divan','Ev/vintage_day_bed',1977,2716,yaw=-90,ton=(0.17,0.15,0.12)),e('Bavul','Ev/vintage_suitcase',2165,2660,yaw=25,dev=True),k('Lamba','Tapinak/vintage_oil_lamp',2060,2700,0.3),e('Sandalye','Ev/gallinera_chair',2330,2300,yaw=20,ton=AH) if 0 else k('Foto','Ev/standing_picture_frame_01',2175,2610,0.3,200)]),
'1cocuk':dict(dosek=(2347,2533,3747,3829,40,55),gizle=['scene5','old_wooden_chair2','theappxr_Tappeto1_NODRACO_standard','Dekor_Cocuk_TekerlekliSandalye'],koy=[
  e('Karyola','Ev/old_bed_frame',2440,3788,yaw=90),e('Raf','Ev/painted_wooden_shelves',2092,3818,yaw=180,ton=BOY),k('RafOrdek','Ev/rubber_duck_toy',2086,3818,116,160),
  e('At','Ev/spinning_wheel_01',1985,3440,yaw=20) if 0 else k('Sepet','Ev/wicker_basket_02',2010,3800,0.3,20)]),
'2cocuk':dict(gizle=['scene10','old_wooden_chair3'],koy=[
  e('Karyola','Ev/old_bed_frame',2440,3788,yaw=90),e('O0','Ev/SchoolChair_01',2306,3560,yaw=172,ton=AH),e('O1','Ev/SchoolChair_01',2395,3528,yaw=186,ton=AH)]),
'1ofis':dict(gizle=['Dk_Ofis_Sandik1'],koy=[
  k('MasaLamba','Ev/desk_lamp_arm_01',2540,1405,93.5,60),e('Cop','Ev/wooden_bucket_01',2400,1290,ton=AH),k('Kalem','Ev/stationery_supplies',2470,1340,94.5,20),e('Raf','Ev/painted_wooden_shelves',2255,1818,yaw=180,ton=AH),k('RafSaat','Ev/mantel_clock_01',2255,1818,115,180)]),
'2ofis':dict(gizle=[],koy=[
  e('Kutu0','Ev/cardboard_box_01',2400,1200,yaw=15),e('Kutu1','Ev/cardboard_box_01',2440,1235,yaw=70) if 0 else e('Kutu1','Ev/cardboard_box_01',2540,1700,yaw=70),e('Kutu2','Ev/cardboard_box_01',2538,1752,yaw=8),e('KutuUst','Ev/cardboard_box_01',2539,1724,36,30,carp=False),k('Fener','Ev/wooden_lantern_01',2420,1450,0.3,40)]),
'1lavabo':dict(gizle=[],koy=[e('Tabure','Ev/wooden_stool_01',2300,990,yaw=8,ton=AH),k('Kova','Ev/wooden_bucket_01',2545,700,0.3,40,AH)]),
'2lavabo':dict(gizle=[],koy=[e('Tabure','Ev/wooden_stool_01',2310,880,yaw=30,ton=AH,dev=True),k('Kova','Ev/wooden_bucket_01',2545,700,0.3,40,AH)]),
'1depo':dict(gizle=[],koy=[k('Takim','Ev/metal_toolbox',232,868,34,20),k('Fener','Ev/Lantern_01',225,990,42.5),e('Kova','Ev/wooden_bucket_01',95,960,ton=AH)]),
'2depo':dict(gizle=[],koy=[k('Fener','Ev/wooden_lantern_01',225,990,42.5,30),e('Fici','Ev/wooden_barrels_01',0,0) if 0 else k('Fare','Ev/street_rat',250,740,0.3,70)]),
'1guvenlik':dict(gizle=[],koy=[k('Termos','Ev/modified_thermos',1110,1110,80,30),k('Teyp','Ev/cassette_player',1445,1112,80,10)]),
'2guvenlik':dict(gizle=[],koy=[k('Termos','Ev/modified_thermos',1055,1120,82.5,80,None)]),
'1tapinak':dict(gizle=[],koy=[e('B0','Ev/painted_wooden_bench',1150,3507,yaw=0,ton=AH),e('B1','Ev/painted_wooden_bench',1335,3507,yaw=0,ton=AH),e('B2','Ev/painted_wooden_bench',1510,3507,yaw=0,ton=AH)]),
'2tapinak':dict(gizle=[],koy=[e('Taht','Ev/WoodenChair_01',1320,3560,yaw=20,ton=AH),e('B0','Ev/painted_wooden_bench',1110,3530,yaw=25,ton=AH,dev=True)]),
'2kutuphane':dict(gizle=['game_ready_rustic_table_with_chairs2'],koy=[
  e('Masa','Ev/round_wooden_table_01',1165,2925,olcek=0.69,ton=AH),e('K0','Ev/gallinera_chair',1246,2834,yaw=40,ton=AH),e('K1','Ev/gallinera_chair',1080,2996,yaw=-130,ton=AH)]),
'2salon':dict(gizle=[],koy=[e('S0','Ev/dining_chair_02',277,2866,yaw=180,ton=DERI),k('Cam','Ev/wine_bottles_01',300,2690,80.5,15)])}
DUZ={'1yatak':['Dekor_HaliYeni_Yatak'],'1cocuk':['Dekor_HaliYeni_Cocuk'],'2cocuk':['Dekor_HaliYeni_Cocuk_2']}   # egik duran, zemine batan halilar
IC={'cocuk':((1927,3298,2570,3840),[(2138,3375),(2000,3700)]),'mutfak':((-173,3363,514,4320),[(417,3440),(440,3750)]),'salon':((67,1566,551,3107),[(475,'K'),(310,1640),(440,2985)]),'kutuphane':((772,2583,1590,3215),[(1335,3130),(850,2940)]),'yatak':((1927,2264,2570,3010),[(2437,2930),(2368,2340)]),'guvenlik':((772,1032,1644,1839),[(1565,1620),(850,1200),(960,1760)]),'depo':((67,560,542,1306),[(465,915),(310,1230)]),'ofis':((1938,1032,2570,1839),[(2092,1760),(2015,1253)]),'tapinak':((776,3471,1590,4080),[(1515,4005),(850,3800)]),'lavabo':((2136,564,2570,1020),[(2210,920)])}
