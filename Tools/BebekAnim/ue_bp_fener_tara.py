"""BP_FirstPersonCharacter: K tusu / FenerAcik zincirini listele (komut satiri, editor kapali)."""
import traceback
import unreal as u
try:
    ar = u.AssetRegistryHelpers.get_asset_registry()
    hits = [a for a in ar.get_assets_by_path('/Game', recursive=True) if str(a.asset_name) == 'BP_FirstPersonCharacter']
    print('BPYOL', [str(a.package_name) for a in hits])
    bp = u.EditorAssetLibrary.load_asset(str(hits[0].package_name))
    gs = list(bp.get_editor_property('ubergraph_pages')) + list(bp.get_editor_property('function_graphs'))
    for g in gs:
        for n in g.get_editor_property('nodes'):
            cn = n.get_class().get_name()
            try: t = str(n.get_node_title(u.NodeTitleType.FULL_TITLE)).replace('\n', ' ')
            except Exception: t = ''
            if 'FenerAcik' in t or 'InputKey' in cn or 'Flash' in t or 'Fener' in t:
                print('NODE', g.get_name(), cn, t[:90])
except Exception:
    print('HATA', traceback.format_exc()[-600:])
print('TARA_BITTI')
