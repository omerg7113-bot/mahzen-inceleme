"""SK_KillerDoll iskeletini JSON'a dokar (kemik, ebeveyn, yerel+global referans poz).
UnrealEditor-Cmd ile calistir (editor KAPALI)."""
import json, os
import unreal as u

CIKIS = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
os.makedirs(CIKIS, exist_ok=True)
sm = u.EditorAssetLibrary.load_asset('/Game/FreeKillerDoll/Asset/Meshes/SKM_KillerDollBase')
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
        return dict(t=[t.translation.x, t.translation.y, t.translation.z],
                    q=[q.x, q.y, q.z, q.w],
                    s=[t.scale3d.x, t.scale3d.y, t.scale3d.z])
    veri.append(dict(ad=ad, ebeveyn=ebeveyn, yerel=d(yer), global_=d(glo)))
with open(os.path.join(CIKIS, 'bebek_iskelet.json'), 'w') as f:
    json.dump(veri, f)
print('ISKELET_TAMAM', len(veri))
