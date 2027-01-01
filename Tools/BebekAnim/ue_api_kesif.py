import unreal as u
seq = u.EditorAssetLibrary.load_asset('/Game/BebekAnim/Bebek_Hazirla')
print('SEQ', type(seq), seq)
print('SEQM', [m for m in dir(u.AnimSequence) if not m.startswith('_')][:400])
print('ADC', [m for m in dir(u.AnimDataController) if not m.startswith('_')])
for k in ('controller', 'data_model', 'data_model_interface'):
    try: print('PROP', k, seq.get_editor_property(k))
    except Exception as e: print('PROPERR', k, str(e)[:80])
