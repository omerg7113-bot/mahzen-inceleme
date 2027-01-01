"""UV katmanlari ve kafa poligonlarinin UV araligi. blender -b cursed_rig.blend --python bl_uv_kontrol.py"""
import bpy, numpy as np
mo = [o for o in bpy.data.objects if o.type == 'MESH'][0]
me = mo.data
print('UVKATMAN', [uv.name for uv in me.uv_layers], 'aktif', me.uv_layers.active.name if me.uv_layers.active else None)
n = len(me.polygons)
c = np.empty(n * 3); me.polygons.foreach_get('center', c); c = c.reshape(-1, 3)
pm = np.empty(n, dtype=np.int32); me.polygons.foreach_get('material_index', pm)
ls = np.empty(n, dtype=np.int32); me.polygons.foreach_get('loop_start', ls)
ad = [s.material.name.split('.')[0] for s in mo.material_slots]
bi = ad.index('Body')
kafa = (pm == bi) & (c[:, 2] > 1.5)
for uv in me.uv_layers:
    a = np.empty(len(me.loops) * 2); uv.data.foreach_get('uv', a); a = a.reshape(-1, 2)
    u0 = a[ls[kafa]]
    print('UV', uv.name, 'kafa poligon UV min', u0.min(0).round(3), 'max', u0.max(0).round(3), 'ortalama', u0.mean(0).round(3))
    gov = (pm == bi) & (c[:, 2] < 1.2)
    u1 = a[ls[gov]]
    print('UV', uv.name, 'govde UV min', u1.min(0).round(3), 'max', u1.max(0).round(3))
