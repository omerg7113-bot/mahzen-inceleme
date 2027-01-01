import traceback, sys
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)) if '__file__' in globals() else '.')
import importlib, mz_ortak
importlib.reload(mz_ortak)
from mz_ortak import *

SC = u.MaterialSamplerType.SAMPLERTYPE_COLOR
SN = u.MaterialSamplerType.SAMPLERTYPE_NORMAL
SL = u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR

NRM2=r"""
float3 tn; tn.xy=Texture2DSample(TN,TNSampler,uv).rg*2-1; tn.y=-tn.y;
tn.xy*=lerp(1,0.6,wet);
tn.xy+=(M3.rg-0.5)*0.7*0.35*fade*(1-0.4*wet);
tn.xy*=lerp(1,0.5,mortar);
tn.z=sqrt(saturate(1-dot(tn.xy,tn.xy)));
float3 Nw=T*tn.x+vd*tn.y+Nn*tn.z;
float ao=saturate((1-0.45*mortar)*(1+(M3.b-0.5)*0.12));
Nrm=float4(Nw,ao);
"""

ALB = ORTAK + r"""
float4 cs=Texture2DSample(TC,TCSampler,uv);
float h=Texture2DSample(TH,THSampler,uv).r;
float mortar=saturate((DerzEsik+DerzW-h)*DerzK);
float3 a=cs.rgb*Parlaklik*Ton.rgb;
a*=(1+(M1.r-0.5)*0.24)*(1-0.2*saturate((M1.b-0.55)*2.8)-0.5*saturate((hz-220)*0.0143)*Is*wallk);
a*=1+(M2.g-0.5)*0.30*(1-mortar);
float wetH=saturate(1-hz/(80+60*M2.r))*wallk;
float wet=saturate(wetH*Islaklik*(0.6+0.8*M1.g));
a*=lerp(1,0.80,wetH*Islaklik);
float g=saturate(1-hz*0.00833)*wallk;
a=lerp(a,float3(0.26,0.25,0.22),saturate((M2.b-0.62)*5)*g*Tuz*0.55);
float mold=saturate((M1.g*0.6+M2.r*0.4-0.6)*5)*g*g*Yosun;
a=lerp(a,float3(0.04,0.055,0.022),mold*0.6);
a*=1-0.18*mortar;
a*=1+(M3.r-0.5)*0.08*fade;
a=clamp(a,0.008,0.45);
float r=Texture2DSample(TR,TRSampler,uv).r;
r=lerp(clamp(r,0.5,0.75),0.88,mortar);
r+=(M2.b-0.5)*0.24+(M3.g-0.5)*0.16*fade;
r*=1-0.58*wet;
r=clamp(r,0.05,1);
"""+NRM2+"""
return float4(a,r);
"""




try:
    P = '/Game/Duvar/Tas/'
    ar = u.AssetRegistryHelpers.get_asset_registry()
    sb = [str(a.asset_name) for a in ar.get_assets_by_path('/Game/Duvar/Tas/StoneBrick001', True)]
    print('StoneBrick001', sb)
    scal_ = dict(Tile=300.0, Parlaklik=0.55, Islaklik=0.45, Tuz=0.5, Yosun=0.4, Is=0.5, DerzEsik=0.72, DerzW=0.02, DerzK=25.0,
                 NormalGuc=1.0, Tip=1.0, ZK0=351.7, ZK1=644.7)
    vec_ = dict(Ton=(0.97, 0.96, 0.90, 1.0))
    texs = dict(
        TC=(P + 'BrickWall08/T_BrickWall08_diff', SC),
        TN=(P + 'BrickWall08/T_BrickWall08_nor_gl', SN),
        TR=(P + 'BrickWall08/T_BrickWall08_rough', SL),
        TH=(P + 'BrickWall08/T_BrickWall08_disp', SL),
    )
    m = build('/Game/Mahzen/Materyal/M_Mahzen_Duvar', ALB, scal_, vec_, texs)
    print('duvar', istatistik(m))
except Exception:
    traceback.print_exc()
