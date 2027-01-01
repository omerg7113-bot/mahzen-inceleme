"""Iki adimli yuz onizleme (editor dunyasinda morph bir kare sonra uygulanir).
MCP'de: exec(open(yol).read()); adim(onceki_ad, yeni_morphlar)  -> onceki ayari ceker, yenisini kurar.
Onizleme aktorleri: TMP_YuzOnizleme + TMP_YuzKamera (bitince temizle() cagir).
"""
import unreal as u

KLASOR = r'C:/Users/KULLANICI/AppData/Local/Temp/claude/s/938897014455/scratchpad/yuz'


def _bul(ad):
    for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        if x.get_actor_label() == ad:
            return x


def adim(onceki_ad, yeni, kaynak=None, gozmat=None):
    a, kam = _bul('TMP_YuzOnizleme'), _bul('TMP_YuzKamera')
    cc = kam.capture_component2d
    dunya = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    if onceki_ad:
        cc.capture_scene()
        u.RenderingLibrary.export_render_target(dunya, cc.get_editor_property('texture_target'), KLASOR, onceki_ad)
    if kaynak:
        cc.set_editor_property('capture_source', kaynak)
    sk = a.skeletal_mesh_component
    if gozmat is not None:
        for slot in ('EyeballRight', 'EyeballLeft'):
            i = sk.get_material_index(slot)
            if i >= 0:
                sk.set_material(i, u.load_asset(gozmat) if gozmat else None)
    if yeni is not None:
        sk.clear_morph_targets()
        for k, v in yeni.items():
            sk.set_morph_target(k, v)


def temizle():
    for ad in ('TMP_YuzOnizleme', 'TMP_YuzKamera'):
        x = _bul(ad)
        if x:
            x.destroy_actor()
