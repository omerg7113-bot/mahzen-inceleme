"""Cursed Doll materyal instance'lari: ust materyal, blend/iki yuzlu/skeletal bayragi, doku-skaler-vektor parametreleri."""
import unreal as u
KLASOR = '/Game/Fab/Cursed_Doll__呪いの人形_/cursed_doll/Materials/'
for ad in ('Body', 'Hair', 'Cloth'):
    m = u.EditorAssetLibrary.load_asset(KLASOR + ad)
    par = m.get_editor_property('parent')
    print('MI', ad, 'parent', par.get_path_name() if par else None)
    base = par
    while base is not None and not isinstance(base, u.Material):
        base = base.get_editor_property('parent') if hasattr(base, 'get_editor_property') else None
    if base is not None:
        d = {}
        for p in ('blend_mode', 'two_sided', 'used_with_skeletal_mesh', 'shading_model', 'opacity_mask_clip_value'):
            try: d[p] = str(base.get_editor_property(p))
            except Exception: d[p] = 'ERR'
        print('MAT', base.get_path_name(), d)
    for p in ('texture_parameter_values', 'scalar_parameter_values', 'vector_parameter_values'):
        try:
            vals = m.get_editor_property(p)
            out = []
            for v in vals:
                info = v.get_editor_property('parameter_info').get_editor_property('name')
                val = v.get_editor_property('parameter_value')
                out.append((str(info), val.get_name() if hasattr(val, 'get_name') else (round(val, 3) if isinstance(val, float) else str(val))))
            print('PAR', ad, p, out)
        except Exception as e:
            print('PARERR', ad, p, str(e)[:60])
