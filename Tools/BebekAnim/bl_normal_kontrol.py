"""Kafa/gövde poligonlarinin normali disa mi bakiyor? blender -b cursed_rig.blend --python bl_normal_kontrol.py"""
import bpy, numpy as np
mo = [o for o in bpy.data.objects if o.type == 'MESH'][0]
me = mo.data
n = len(me.polygons)
c = np.empty(n * 3); me.polygons.foreach_get('center', c); c = c.reshape(-1, 3)
nr = np.empty(n * 3); me.polygons.foreach_get('normal', nr); nr = nr.reshape(-1, 3)
pm = np.empty(n, dtype=np.int32); me.polygons.foreach_get('material_index', pm)
ad = [s.material.name.split('.')[0] for s in mo.material_slots]
merkez_baş = np.array([0.0, 0.0, 1.9])
for idx, a in enumerate(ad):
    m = pm == idx
    if a == 'Body':
        for ad2, mm in (('kafa z>1.4', m & (c[:, 2] > 1.4)), ('govde z<1.4', m & (c[:, 2] <= 1.4))):
            if mm.sum() == 0: continue
            v = c[mm] - (merkez_baş if 'kafa' in ad2 else np.array([0.0, 0.0, 0.9]))
            d = (v * nr[mm]).sum(1)
            print('NORMAL', a, ad2, 'poligon', int(mm.sum()), 'disa bakan', round(float((d > 0).mean()), 3))
    else:
        v = c[m] - np.array([0.0, 0.0, 1.0]); d = (v * nr[m]).sum(1)
        print('NORMAL', a, 'poligon', int(m.sum()), 'disa bakan', round(float((d > 0).mean()), 3))
