"""Kapi/kasa icin gercek geometrik hasar + vertex maskeleri (03.11).
Vertex rengi: R = sahte AO (oluk/dis), G = kenar asinmasi + oyuk, B = zemin kiri, A = el/yag bolgesi (kulp).
"""
import bmesh, math
from mathutils import Vector, noise


def subdiv(bm, maxlen, rounds=4):
    for _ in range(rounds):
        edges = [e for e in bm.edges if e.calc_length() > maxlen]
        if not edges:
            break
        bmesh.ops.subdivide_edges(bm, edges=edges, cuts=1, use_grid_fill=True)


def displace(bm, seed, warp=0.35, dent=0.55, scratch=0.30):
    """Eğrilik (warp), oyuklar (dent), ince cizik/centik (scratch). Pirinc (mat 1) vertexlerine dokunmaz."""
    bm.normal_update()
    off = Vector((seed * 17.3, seed * 5.1, seed * 9.7))
    depth = {}
    for v in bm.verts:
        if any(f.material_index == 1 for f in v.link_faces):
            depth[v.index] = 0.0
            continue
        p = v.co + off
        d = warp * noise.noise(p * 0.012)
        g = noise.noise(p * 0.08)
        dent_d = max(0.0, g - 0.42) * dent * 1.6
        sc = max(0.0, noise.noise(Vector((p.x * 0.5, p.y * 0.5, p.z * 0.5))) - 0.5) * scratch * 1.4
        d -= dent_d + sc
        v.co += v.normal * d
        depth[v.index] = dent_d + sc
    return depth


def edge_wear(bm):
    wear = {v.index: 0.0 for v in bm.verts}
    for e in bm.edges:
        if len(e.link_faces) == 2:
            ang = e.calc_face_angle_signed(0.0)
            if ang > 0.10:
                w = min(1.0, ang / 0.6)
                for v in e.verts:
                    wear[v.index] = max(wear[v.index], w)
    return wear


def paint_colors(bm, depth, ao_fn, dirt_h, hand=None):
    """hand = (x, z, yaricap) -> A kanali."""
    cl = bm.loops.layers.float_color.get("Col") or bm.loops.layers.float_color.new("Col")
    # FBX'te vertex rengi guvenilir gelmiyor: maskeler UV1=(R,G), UV2=(B,A). UE importta V'yi cevirir -> 1-deger yaz.
    m1 = bm.loops.layers.uv.get("Mask1") or bm.loops.layers.uv.new("Mask1")
    m2 = bm.loops.layers.uv.get("Mask2") or bm.loops.layers.uv.new("Mask2")
    wear = edge_wear(bm)
    for f in bm.faces:
        for l in f.loops:
            v = l.vert
            c = v.co
            dp = depth.get(v.index, 0.0)
            ao = max(0.0, min(1.0, ao_fn(c) * (1.0 - min(1.0, dp / 0.6) * 0.45)))
            g = min(1.0, wear[v.index] + min(1.0, dp / 0.5) * 0.55)
            b = max(0.0, 1.0 - c.z / dirt_h)
            a = 0.0
            if hand:
                d2 = (c.x - hand[0]) ** 2 + (c.z - hand[1]) ** 2
                a = math.exp(-d2 / (2.0 * hand[2] ** 2))
            l[cl] = (ao, g, b, a)
            l[m1].uv = (ao, 1.0 - g)
            l[m2].uv = (b, 1.0 - a)
