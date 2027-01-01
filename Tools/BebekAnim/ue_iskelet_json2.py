"""Verilen skeletal mesh'in iskeletini JSON'a dokar. Ortam: ISK_MESH, ISK_CIKTI (dosya adi, SourceAssets/BebekAnim altina)."""
import json, os
import unreal as u

CIKIS = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
MESH = os.environ.get('ISK_MESH', '/Game/BebekAnim/Cursed/SKM_CursedDoll')
AD = os.environ.get('ISK_CIKTI', 'cursed_iskelet.json')
sm = u.EditorAssetLibrary.load_asset(MESH)
mod = u.SkeletonModifier()
mod.set_skeletal_mesh(sm)
veri = []
for ad in mod.get_all_bone_names():
    ad = str(ad)
    ebeveyn = str(mod.get_parent_name(ad))
    yer = mod.get_bone_transform(ad, False)
    glo = mod.get_bone_transform(ad, True)
    def d(t):
        q = t.rotation
        return dict(t=[t.translation.x, t.translation.y, t.translation.z], q=[q.x, q.y, q.z, q.w], s=[t.scale3d.x, t.scale3d.y, t.scale3d.z])
    veri.append(dict(ad=ad, ebeveyn=ebeveyn, yerel=d(yer), global_=d(glo)))
json.dump(veri, open(os.path.join(CIKIS, AD), 'w'))
print('ISKELET_TAMAM', len(veri), [v['ad'] for v in veri][:6])
for ad in ('root', 'pelvis', 'head', 'clavicle_r', 'upperarm_r', 'hand_r', 'thigh_r', 'foot_r', 'ball_r'):
    for v in veri:
        if v['ad'] == ad: print('K', ad, v['ebeveyn'], [round(c, 1) for c in v['global_']['t']])
