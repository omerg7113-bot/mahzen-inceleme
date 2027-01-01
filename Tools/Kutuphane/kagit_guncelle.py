"""M_EskiKagit'in yalniz kodunu malzeme.py'deki KAGIT ile yeniler; ornekler ve baglantilar durur. KAYDET=True: dosyayi kaydeder."""
import unreal as u
_k=u.SystemLibrary.get_project_directory(); exec(open(_k+'Tools/Kutuphane/malzeme.py',encoding='utf-8').read().split('def odalar_kur')[0])
m=u.load_asset(K+'/M_EskiKagit'); c=MEL.get_material_property_input_node(m,MP.MP_BASE_COLOR); c.set_editor_property('code',GUR+KAGIT); MEL.recompile_material(m)
print('komut',MEL.get_statistics(m).num_pixel_shader_instructions,'kayit',EAL.save_loaded_asset(m,False) if globals().get('KAYDET') else 'yok')
