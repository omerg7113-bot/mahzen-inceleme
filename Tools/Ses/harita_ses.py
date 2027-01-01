# Oda sesleri (editorde, PIE kapali): harita_ses('Karakol'|'Mezbaha'|'YatiliOkul'|'Otel'). Aktorler SES_ ile baslar, tekrar calistirilabilir.
import unreal as u
H='/Game/Audio/Harita/'
# (oda etiketi parcasi, ses, seviye, duyulma uzakligi cm, perde)
ODA={
'Karakol':[('Kazan dairesi','Kar_Kazan',.8,1100,1.),('Jeneratör','Kar_Jenerator',.8,1200,1.),('Müracaat','Kar_Telsiz',.30,700,1.),('Kamera odası','Kar_Parazit',.22,600,1.),('Garaj','Kar_Havalandirma',.5,1000,.9),('Memur odası','Kar_Floresan',.35,650,1.),('Sorgu odası','Kar_Floresan',.45,650,.94),('Arşiv','Kar_Havalandirma',.4,900,1.05),('Bekleme','Oku_Saat',.35,700,.95)],
'Mezbaha':[('Soğuk depo','Mez_Sogutucu',.9,1300,1.),('Dondurucu','Mez_Sogutucu',.8,1100,.88),('Kesim salonu','Mez_Makine',.7,1500,1.),('Paketleme','Mez_Makine',.5,1100,1.08),('Ağıl','Mez_Sinek',.5,800,1.),('Bayıltma','Mez_Sinek',.35,700,.94),('Duşlar','Ote_Dus',.25,700,.9),('Ofis','Kar_Floresan',.35,650,1.)],
'YatiliOkul':[('Kütüphane','Oku_Saat',.5,900,1.),('Etüt','Oku_Saat',.35,700,.96),('Ortak duş','Ote_Dus',.45,900,1.),('Spor salonu','Oku_Ruzgar',.5,1300,1.),('Kız yatakhanesi','Oku_Ruzgar',.35,900,1.08),('Müdür odası','Oku_Saat',.45,800,1.04),('Laboratuvar','Kar_Floresan',.4,700,1.),('Çamaşırhane','Mez_Sogutucu',.4,900,1.1)],
'Otel':[('Restoran','Ote_Gramofon',.5,1100,1.),('Balo salonu','Ote_Kalabalik',.22,1100,.82),('Kazan dairesi','Kar_Kazan',.8,1100,.95),('Oda 3','Ote_Dus',.5,800,1.),('Lobi','Oku_Saat',.5,1100,.9),('Çamaşırhane','Mez_Sogutucu',.5,900,1.1),('Asansör bodrum','Ote_AsansorMotor',.30,900,.92),('Mutfak','Mez_Sinek',.35,700,1.)]}
RAST={
'Karakol':(['Kar_Parmaklik','Ort_UzakVurus','Ort_MetalKapiKapat','Oku_SiraSurt','Ort_UzakCiglik'],.45),
'Mezbaha':(['Mez_ZincirSalla','Mez_KancaRay','Mez_DomuzHomurtu','Ort_UzakVurus','Mez_Testere'],.5),
'YatiliOkul':(['Oku_Fisilti','Oku_CocukGulme','Oku_KosanAdim','Oku_Tebesir','Oku_SiraSurt','Oku_Piyano','Oku_KapiKapat'],.42),
'Otel':(['Ote_UstKatAdim','Ote_ResepsiyonZil','Ote_AsansorDing','Oku_KapiKapat','Ort_KapiKilitli','Oku_Piyano'],.42)}
def harita_ses(ad):
    S=u.get_editor_subsystem(u.EditorActorSubsystem); w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(); assert w.get_name()==ad,(w.get_name(),ad)
    eks=[k for k in {x[1] for x in ODA[ad]}|set(RAST[ad][0]) if not u.load_asset(H+k)]; assert not eks,('eksik ses',eks)
    A=S.get_all_level_actors()
    for a in A:
        if a.get_actor_label().startswith('SES_'): S.destroy_actor(a)
    Z={a.get_actor_label():a.get_actor_bounds(False) for a in S.get_all_level_actors() if a.get_actor_label().startswith('KK_Zemin_')}
    def koy(ses,p,sev,uzak,perde,et):
        a=S.spawn_actor_from_class(u.AmbientSound,p); a.set_actor_label('SES_'+et); a.set_folder_path('Ses'); c=a.audio_component
        for n,v in (('sound',u.load_asset(H+ses)),('volume_multiplier',sev),('pitch_multiplier',perde),('sound_class_override',u.load_asset('/Game/Mahzen/Audio/SC_Efekt')),('allow_spatialization',True),('override_attenuation',True)): c.set_editor_property(n,v)
        q=u.SoundAttenuationSettings()
        for n,v in (('attenuation_shape_extents',u.Vector(150,0,0)),('falloff_distance',float(uzak)),('distance_algorithm',u.AttenuationDistanceModel.NATURAL_SOUND),('enable_occlusion',True),('occlusion_volume_attenuation',.4)): q.set_editor_property(n,v)
        c.set_editor_property('attenuation_overrides',q)
    yok=[]
    for o,ses,sev,uzak,perde in ODA[ad]:
        b=Z.get('KK_Zemin_'+o)
        if not b: yok.append(o); continue
        koy(ses,b[0]+u.Vector(0,0,150),sev,uzak,perde,o+'_'+ses)
    L,sev=RAST[ad]; a=S.spawn_actor_from_class(u.AmbiyansTesadufi,u.Vector(1500,1500,800)); a.set_actor_label('SES_Rasgele'); a.set_folder_path('Ses'); a.set_editor_property('sesler',[u.load_asset(H+k) for k in L]); a.set_editor_property('sonum',u.load_asset('/Game/Audio/Att_Ugultu'))
    for n,v in dict(min_aralik=28.,max_aralik=70.,min_mesafe=900.,max_mesafe=2400.,seviye=sev,perde_min=.9,perde_max=1.05).items(): a.set_editor_property(n,v)
    print('SES',ad,'oda',len(ODA[ad])-len(yok),'bulunamayan',yok,'rastgele',len(L))
