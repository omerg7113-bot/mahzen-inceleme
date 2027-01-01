"""M_Buhurdan_Metal3: kararmis pirinc + is (kurum) + pas lekeleri. Noise dugumunun ozelliklerine DOKUNMA (Python'dan ayarlamak editoru cokertti 14.12);
olcek, giris konumunu carparak verilir. Noise varsayilani -1..1 cikis verir.
"""
import traceback, unreal as u

ml = u.MaterialEditingLibrary


def kur():
    yol = '/Game/Lanet/M_Buhurdan_Metal3'
    if u.EditorAssetLibrary.does_asset_exist(yol):
        print('METAL zaten var, atlandi')
        return u.load_asset(yol)
    m = u.AssetToolsHelpers.get_asset_tools().create_asset('M_Buhurdan_Metal3', '/Game/Lanet', u.Material, u.MaterialFactoryNew())

    def N(cls, x, y):
        return ml.create_material_expression(m, cls, x, y)

    def C(v, x, y):
        c = N(u.MaterialExpressionConstant, x, y)
        c.set_editor_property('r', v)
        return c

    def C3(r, g, b, x, y):
        c = N(u.MaterialExpressionConstant3Vector, x, y)
        c.set_editor_property('constant', u.LinearColor(r, g, b, 1.0))
        return c

    def W(a, b, x, y, cls):
        e = N(cls, x, y)
        ml.connect_material_expressions(a, '', e, 'A')
        ml.connect_material_expressions(b, '', e, 'B')
        return e

    def L(a, b, al, x, y):
        l = N(u.MaterialExpressionLinearInterpolate, x, y)
        ml.connect_material_expressions(a, '', l, 'A')
        ml.connect_material_expressions(b, '', l, 'B')
        ml.connect_material_expressions(al, '', l, 'Alpha')
        return l

    uv = N(u.MaterialExpressionTextureCoordinate, -1700, 0)

    def noise(olcek, z, y):
        """UV * olcek, sabit z ile 3 boyuta cikar, varsayilan Noise'a ver."""
        sk = W(uv, C(olcek, -1650, y + 90), -1500, y, u.MaterialExpressionMultiply)
        p = N(u.MaterialExpressionAppendVector, -1330, y)
        ml.connect_material_expressions(sk, '', p, 'A')
        ml.connect_material_expressions(C(z, -1420, y + 90), '', p, 'B')
        nz = N(u.MaterialExpressionNoise, -1160, y)
        ml.connect_material_expressions(p, '', nz, 'Position')
        return nz

    def maske(n, bias, guc, x, y):
        mu = W(n, C(guc, x - 120, y + 70), x, y, u.MaterialExpressionMultiply)
        ad = W(mu, C(bias, x, y + 70), x + 160, y, u.MaterialExpressionAdd)
        sa = N(u.MaterialExpressionSaturate, x + 320, y)
        ml.connect_material_expressions(ad, '', sa, '')
        return sa

    n_pas = noise(5.0, 0.37, -300)
    n_is = noise(3.0, 7.9, 100)
    n_in = noise(40.0, 3.1, 500)
    pas = maske(n_pas, -0.55, 3.2, -850, -300)
    iss = maske(n_is, -0.35, 2.8, -850, 100)
    taban = C3(0.085, 0.062, 0.032, -450, -380)
    isr = C3(0.016, 0.014, 0.012, -450, -280)
    pasr = C3(0.34, 0.125, 0.04, -450, -180)
    k1 = L(taban, isr, iss, -250, -330)
    k2 = L(k1, pasr, pas, -50, -280)
    ton = W(C(0.85, -150, 500), W(n_in, C(0.18, -300, 600), -150, 560, u.MaterialExpressionMultiply), 50, 500, u.MaterialExpressionAdd)
    renk = W(k2, ton, 250, -250, u.MaterialExpressionMultiply)
    ml.connect_material_property(renk, '', u.MaterialProperty.MP_BASE_COLOR)
    r1 = L(C(0.40, -450, 0), C(0.66, -450, 40), iss, -250, 0)
    r2 = L(r1, C(0.93, -250, 100), pas, -50, 30)
    ml.connect_material_property(r2, '', u.MaterialProperty.MP_ROUGHNESS)
    me1 = W(pas, C(0.55, -200, 220), -50, 200, u.MaterialExpressionMultiply)
    one = N(u.MaterialExpressionSubtract, 150, 200)
    ml.connect_material_expressions(C(0.82, 20, 260), '', one, 'A'); ml.connect_material_expressions(me1, '', one, 'B')
    ml.connect_material_property(one, '', u.MaterialProperty.MP_METALLIC)
    ml.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m)
    print('METAL KURULDU, ifade', ml.get_num_material_expressions(m))
    return m


try:
    kur()
except Exception:
    traceback.print_exc()
