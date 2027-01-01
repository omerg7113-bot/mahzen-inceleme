"""EDITOR ACIKKEN (MCP execute_python ile exec): hazir /Game/UAL/<paket> animasyonlarini MH_Kiz govdesine retarget eder.
Commandlet'te calismaz (Slate gerekir)."""
import traceback
import unreal as u

HEDEF_MESH = "/Game/MetaHumans/MH_Kiz/Body/SKM_MH_Kiz_BodyMesh"
SONUC = []


def calistir(ad, mesh_ad):
    try:
        kaynak = u.load_asset("/Game/UAL/%s/%s" % (ad, mesh_ad))
        hedef = u.load_asset(HEDEF_MESH)
        rt = u.load_asset("/Game/UAL/%s/RTG_%s_MH" % (ad, ad))
        liste = u.EditorAssetLibrary.list_assets("/Game/UAL/" + ad)
        anims = [a for a in liste if u.load_asset(a).get_class().get_name() == "AnimSequence"]
        secili = [u.EditorAssetLibrary.find_asset_data(a) for a in anims]
        r = u.IKRetargetBatchOperation.duplicate_and_retarget(secili, kaynak, hedef, rt, "", "", "MH_", "", False)
        SONUC.append((ad, len(secili), len(r)))
        print("UALRT", ad, len(secili), len(r))
    except Exception:
        traceback.print_exc()
