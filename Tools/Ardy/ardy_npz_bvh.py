"""NVIDIA ARDY (cskel27) .npz -> BVH. Kullanim:  py Tools/Ardy/ardy_npz_bvh.py klip.npz [cikti.bvh] [--dogrula]
Iskelet (27 eklem, Mixamo adlari) ardy/skeleton/definitions.py'den. npz: local_rot_mats [T,27,3,3], global_rot_mats, posed_joints [T,27,3]
(metre, Y yukari), root_positions, fps. Kemik ofsetleri posed_joints'ten cikarilir: off = Rg_ebeveyn^T (p - p_ebeveyn).
BVH birimi santimetre, donus sirasi ZXY. --dogrula: BVH'nin ileri kinematigi posed_joints ile karsilastirilir."""
import sys
import numpy as np

ADLAR = ["Hips", "Spine", "Spine1", "Spine2", "Spine3", "Neck", "Head", "RightShoulder", "RightArm", "RightForeArm", "RightHand",
         "RightHandEnd", "RightHandThumb1", "LeftShoulder", "LeftArm", "LeftForeArm", "LeftHand", "LeftHandEnd", "LeftHandThumb1",
         "RightUpLeg", "RightLeg", "RightFoot", "RightToeBase", "LeftUpLeg", "LeftLeg", "LeftFoot", "LeftToeBase"]
EBV = ["", "Hips", "Spine", "Spine1", "Spine2", "Spine3", "Neck", "Spine3", "RightShoulder", "RightArm", "RightForeArm", "RightHand",
       "RightHand", "Spine3", "LeftShoulder", "LeftArm", "LeftForeArm", "LeftHand", "LeftHand", "Hips", "RightUpLeg", "RightLeg",
       "RightFoot", "Hips", "LeftUpLeg", "LeftLeg", "LeftFoot"]
PAR = [-1 if e == "" else ADLAR.index(e) for e in EBV]
COCUK = {i: [j for j in range(27) if PAR[j] == i] for i in range(27)}


def euler_zxy(R):
    """R (3,3) = Rz(z) @ Rx(x) @ Ry(y)  ->  (z, x, y) derece."""
    x = np.arcsin(np.clip(R[2, 1], -1, 1))
    if abs(R[2, 1]) < 0.99999:
        z = np.arctan2(-R[0, 1], R[1, 1]); y = np.arctan2(-R[2, 0], R[2, 2])
    else:
        z = np.arctan2(R[1, 0], R[0, 0]); y = 0.0
    return np.degrees([z, x, y])


def donustur(npz_yol, bvh_yol):
    z = np.load(npz_yol, allow_pickle=True)
    P = z["posed_joints"].astype(np.float64); Rl = z["local_rot_mats"].astype(np.float64); Rg = z["global_rot_mats"].astype(np.float64)
    fps = float(z["fps"]); T = P.shape[0]
    ofs = np.zeros((27, 3))
    for j in range(1, 27):
        ofs[j] = np.mean([Rg[t, PAR[j]].T @ (P[t, j] - P[t, PAR[j]]) for t in range(T)], axis=0)
    ofs *= 100.0                                                     # cm
    satir = ["HIERARCHY"]

    def yaz(j, d):
        pre = "\t" * d
        satir.append(f"{pre}{'ROOT' if j == 0 else 'JOINT'} {ADLAR[j]}")
        satir.append(pre + "{")
        satir.append(f"{pre}\tOFFSET {ofs[j,0]:.5f} {ofs[j,1]:.5f} {ofs[j,2]:.5f}")
        satir.append(f"{pre}\tCHANNELS {6 if j == 0 else 3} " + ("Xposition Yposition Zposition " if j == 0 else "") + "Zrotation Xrotation Yrotation")
        if COCUK[j]:
            for c in COCUK[j]:
                yaz(c, d + 1)
        else:
            satir.append(f"{pre}\tEnd Site"); satir.append(pre + "\t{"); satir.append(f"{pre}\t\tOFFSET 0 0 0"); satir.append(pre + "\t}")
        satir.append(pre + "}")
    yaz(0, 0)
    satir += ["MOTION", f"Frames: {T}", f"Frame Time: {1.0 / fps:.6f}"]
    sira = []
    def gez(j):
        sira.append(j)
        for c in COCUK[j]: gez(c)
    gez(0)
    for t in range(T):
        v = list((P[t, 0] * 100.0))
        for j in sira:
            v += list(euler_zxy(Rl[t, j]))
        satir.append(" ".join(f"{x:.5f}" for x in v))
    open(bvh_yol, "w", encoding="utf-8").write("\n".join(satir) + "\n")
    return P, Rl, ofs, sira, T


def dogrula(P, Rl, ofs, T):
    """BVH'deki bilgiyle (ofs, yerel donus) ileri kinematik; posed_joints ile en buyuk sapma (cm)."""
    en = 0.0
    for t in range(T):
        G = [None] * 27; K = [None] * 27
        for j in range(27):
            if PAR[j] < 0:
                K[j] = Rl[t, j]; G[j] = P[t, 0] * 100.0
            else:
                K[j] = K[PAR[j]] @ Rl[t, j]; G[j] = G[PAR[j]] + K[PAR[j]] @ ofs[j]
        en = max(en, float(np.abs(np.array(G) - P[t] * 100.0).max()))
    return en


if __name__ == "__main__":
    a = [x for x in sys.argv[1:] if not x.startswith("--")]
    npz = a[0]; out = a[1] if len(a) > 1 else npz.rsplit(".", 1)[0] + ".bvh"
    P, Rl, ofs, sira, T = donustur(npz, out)
    print("yazildi", out, "kare", T)
    if "--dogrula" in sys.argv:
        print("ileri kinematik en buyuk sapma (cm):", round(dogrula(P, Rl, ofs, T), 4))
