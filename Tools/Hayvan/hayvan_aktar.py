"""Cokmeyle yarim kalan hayvan indirmelerini ice aktarir (Saved/Hayvanlar). EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
Sirtlanin FBX'i yeni (Interchange) aktariciyi cokertiyordu; eski FBX aktaricisi kullanilir."""
import os
import traceback
import unreal as u

K = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), "Hayvanlar")
H = "/Game/Hayvanlar"
AT = u.AssetToolsHelpers.get_asset_tools()
EAL = u.EditorAssetLibrary
MEL = u.MaterialEditingLibrary


def kaydet_klasor(yol):
    EAL.save_directory(yol, only_if_is_dirty=False, recursive=True)


def ozet(yol):
    say = {}
    for a in EAL.list_assets(yol, recursive=True):
        d = EAL.find_asset_data(a)
        s = str(d.asset_class_path.asset_name)
        say[s] = say.get(s, 0) + 1
    print("HY ozet", yol, say)


def ice_al(dosya, hedef, secenek=None):
    t = u.AssetImportTask()
    t.filename = dosya
    t.destination_path = hedef
    t.automated = True
    t.replace_existing = True
    t.save = True
    if secenek:
        t.options = secenek
    AT.import_asset_tasks([t])
    return [str(p) for p in t.get_editor_property("imported_object_paths")]


def sirtlan():
    hedef = H + "/Sirtlan"
    u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    o = u.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", u.FBXImportType.FBXIT_SKELETAL_MESH)
    o.set_editor_property("import_animations", True)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("create_physics_asset", True)
    ad = o.get_editor_property("anim_sequence_import_data")
    ad.set_editor_property("use_default_sample_rate", True)     # aksi halde ~1900 fps ornekleniyor (3 GB)
    ad.set_editor_property("custom_sample_rate", 30)
    ad.set_editor_property("snap_to_closest_frame_boundary", True)
    yollar = ice_al(os.path.join(K, "sirtlan", "FbxUE5", "Hyenas_A1.Fbx"), hedef, o)
    print("HY sirtlan fbx", len(yollar))
    dk = {}
    for ek in ("Diffuse", "Normal", "Opacity"):
        ice_al(os.path.join(K, "sirtlan", "Hyenas_A1_%s.png" % ek), hedef + "/Doku")
        dk[ek] = u.load_asset(hedef + "/Doku/Hyenas_A1_%s" % ek)
    dk["Normal"].set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
    dk["Normal"].set_editor_property("srgb", False)
    m = AT.create_asset("M_Sirtlan", hedef, u.Material, u.MaterialFactoryNew()) if not EAL.does_asset_exist(hedef + "/M_Sirtlan") else u.load_asset(hedef + "/M_Sirtlan")
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_skeletal_mesh", True)
    d = MEL.create_material_expression(m, u.MaterialExpressionTextureSample, -500, -300)
    d.set_editor_property("texture", dk["Diffuse"])
    n = MEL.create_material_expression(m, u.MaterialExpressionTextureSample, -500, 0)
    n.set_editor_property("texture", dk["Normal"])
    n.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    op = MEL.create_material_expression(m, u.MaterialExpressionTextureSample, -500, 300)
    op.set_editor_property("texture", dk["Opacity"])
    r = MEL.create_material_expression(m, u.MaterialExpressionConstant, -500, 600)
    r.set_editor_property("r", 0.85)
    MEL.connect_material_property(d, "RGB", u.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(n, "RGB", u.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(op, "R", u.MaterialProperty.MP_OPACITY_MASK)
    MEL.connect_material_property(r, "", u.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m)
    for a in EAL.list_assets(hedef, recursive=True):
        x = u.load_asset(a)
        if isinstance(x, u.SkeletalMesh):
            mats = x.get_editor_property("materials")
            for i in range(len(mats)):
                s = mats[i]
                s.set_editor_property("material_interface", m)
                mats[i] = s
            x.set_editor_property("materials", mats)
    kaydet_klasor(hedef)
    ozet(hedef)


def glb(ad, dosya, klasor):
    hedef = H + "/" + klasor
    yollar = ice_al(dosya, hedef)
    print("HY", ad, "ice aktarilan", len(yollar))
    kaydet_klasor(hedef)
    ozet(hedef)


for ad, is_ in (("karga", lambda: glb("karga", os.path.join(K, "karga", "game_ready_crow.glb"), "Karga")),
                ("grimhound", lambda: glb("grimhound", os.path.join(K, "grimhound", "grimhound_rig.glb"), "Grimhound")),
                ("sirtlan", sirtlan)):
    if EAL.does_directory_exist(H + "/" + ad.capitalize()) and EAL.list_assets(H + "/" + ad.capitalize()):
        continue      # zaten aktarilmis
    try:
        print("HY BASLA", ad)
        is_()
        print("HY BITTI", ad)
    except Exception:
        print("HY HATA", ad, traceback.format_exc())
print("HY TAMAM")
