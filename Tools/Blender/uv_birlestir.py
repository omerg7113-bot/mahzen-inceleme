"""Disleri ikinci UV kanalindan BIRINCI kanala tasir.

Hata: boru hattinda protezin UV katmani "UVMap" diye adlandirilmisti, kizin
katmani ise FBX import'undan "Channel0" geliyordu. Blender nesneleri
birlestirirken katmanlari ADA gore eslestirdigi icin iki ayri kanal olustu:
  Channel0 -> govde + agiz boslugu   (disler hep 0,0)
  UVMap    -> sadece disler
Materyal UV0'i ornekledigi icin disler dokunun bos siyah kosesini cekiyordu.
Bu betik dis looplarinin UV'sini Channel0'a kopyalar, ikinci kanali siler,
blend'i ve FBX'i yeniden yazar.
"""
import bpy, os

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))
me = mesh.data
print("katmanlar:", [l.name for l in me.uv_layers])
if len(me.uv_layers) < 2:
    print("tek kanal var, yapacak bir sey yok")
else:
    ana, ikinci = me.uv_layers[0], me.uv_layers[1]
    dis_slot = next(i for i, m in enumerate(me.materials) if m and m.name.startswith("Tooth_M"))
    tasinan = 0
    for p in me.polygons:
        if p.material_index != dis_slot:
            continue
        for l in p.loop_indices:
            ana.data[l].uv = ikinci.data[l].uv
            tasinan += 1
    print("tasinan dis loop:", tasinan)
    me.uv_layers.remove(ikinci)
    print("ikinci kanal silindi; kalan:", [l.name for l in me.uv_layers])

# dogrulama: her slotun UV araligi
for slot_adi in ["tripo", "M_Agiz_Ici", "Tooth_M"]:
    s = next((i for i, m in enumerate(me.materials) if m and m.name.startswith(slot_adi)), None)
    if s is None:
        continue
    us = [me.uv_layers[0].data[l].uv[0] for p in me.polygons if p.material_index == s for l in p.loop_indices]
    vs = [me.uv_layers[0].data[l].uv[1] for p in me.polygons if p.material_index == s for l in p.loop_indices]
    print("  %-12s u[%.3f..%.3f] v[%.3f..%.3f] loop=%d" % (slot_adi, min(us), max(us), min(vs), max(vs), len(us)))

bpy.ops.wm.save_mainfile()
bpy.ops.export_scene.fbx(filepath=os.path.join(K, "kiz_final.fbx"), use_selection=False,
                         object_types={'ARMATURE', 'MESH'}, use_mesh_modifiers=False,
                         mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         path_mode='AUTO')
print("FBX ->", os.path.getsize(os.path.join(K, "kiz_final.fbx")))
