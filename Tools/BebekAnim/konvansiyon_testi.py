import json, os, sys
d = json.load(open(os.path.join(os.path.dirname(__file__), '..', '..', 'SourceAssets', 'BebekAnim', 'bebek_iskelet.json')))
by = {b['ad']: b for b in d}

def mul(a, b):  # Hamilton, (x,y,z,w): a*b
    ax, ay, az, aw = a; bx, by_, bz, bw = b
    return (aw*bx + ax*bw + ay*bz - az*by_, aw*by_ - ax*bz + ay*bw + az*bx,
            aw*bz + ax*by_ - ay*bx + az*bw, aw*bw - ax*bx - ay*by_ - az*bz)

def conj(q): return (-q[0], -q[1], -q[2], q[3])

def rot(q, v):
    p = (v[0], v[1], v[2], 0.0)
    r = mul(mul(q, p), conj(q))
    return r[:3]

def ayni(a, b):
    return max(abs(x-y) for x, y in zip(a, b)) < 1e-3 or max(abs(x+y) for x, y in zip(a, b)) < 1e-3

ok_pl = ok_lp = 0; n = 0
pos_ok = 0
for b in d:
    if b['ebeveyn'] in (None, 'None', ''): continue
    p = by[b['ebeveyn']]
    qp = tuple(p['global_']['q']); ql = tuple(b['yerel']['q']); qg = tuple(b['global_']['q'])
    n += 1
    ok_pl += ayni(mul(qp, ql), qg)
    ok_lp += ayni(mul(ql, qp), qg)
    t = rot(qp, b['yerel']['t']); gp = p['global_']['t']
    pos_ok += max(abs(gp[i] + t[i] - b['global_']['t'][i]) for i in range(3)) < 0.05
print('n', n, 'parent*local', ok_pl, 'local*parent', ok_lp, 'pos', pos_ok)
print('scale ornek', by['pelvis']['yerel']['s'], by['hand_r']['yerel']['s'])
