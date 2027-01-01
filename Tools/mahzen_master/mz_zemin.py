import traceback, sys
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)) if '__file__' in globals() else '.')
import importlib, mz_ortak
importlib.reload(mz_ortak)
from mz_ortak import *
SC = u.MaterialSamplerType.SAMPLERTYPE_COLOR
SN = u.MaterialSamplerType.SAMPLERTYPE_NORMAL
SL = u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR

ZEM = ORTAK + r"""
float row=floor(WP.y/PlakaBoyu);
float hr=frac(sin(row*12.9898)*43758.5453);
float xs=(WP.x+hr*PlakaBoyu)/PlakaBoyu;
float id=frac(sin(dot(float2(floor(xs),row),float2(12.9898,78.233)))*43758.5453);
float id2=frac(id*7.31);
float2 lc=float2(frac(xs),frac(WP.y/PlakaBoyu));
float2 ed=min(lc,1-lc)*PlakaBoyu;
float dw=DerzGen*(1+(id2-0.5)*0.4);
float groove=saturate(1-(min(ed.x,ed.y)-dw*0.5)*1.5);
uv+=float2(id,id2)*7.3;
float h=Texture2DSample(TH,THSampler,uv).r;
if(Tip>1.5){ groove=saturate((SoilEsik-h)*8); }
float3 a=Texture2DSample(TC,TCSampler,uv).rgb*Parlaklik*Ton.rgb;
a*=(1+(M1.r-0.5)*0.24)*(1+(id-0.5)*0.2)*float3(1+(id2-0.5)*0.06,1,1-(id2-0.5)*0.06);
a*=1+(M2.g-0.5)*0.25;
float wear=saturate((M1.b-0.6)*3);
a*=1+0.25*wear;
float wet=saturate((M1.g*0.75+M2.b*0.25-(0.85-Islaklik*0.35))*10);
float pud=saturate((wet-0.7)*3.3)*Birikinti;
a*=1-0.3*wet-0.28*pud;
a=lerp(a,float3(0.05,0.042,0.032)*Parlaklik*2.2,groove*0.8);
a*=1+(M3.r-0.5)*0.08*fade;
a=clamp(a,0.008,0.45);
float r=Texture2DSample(TR,TRSampler,uv).r;
r+=(id2-0.5)*0.24+(M3.g-0.5)*0.16*fade;
r*=1-0.3*wear;
r=lerp(r,0.9,groove);
r*=1-0.58*wet;
r=lerp(r,0.05,pud);
r=clamp(r,0.05,1);
float3 tn; tn.xy=Texture2DSample(TN,TNSampler,uv).rg*2-1; tn.y=-tn.y;
tn.xy*=lerp(1,0.5,groove)*(1-0.4*wet)*(1-0.9*pud);
tn.xy+=(M3.rg-0.5)*0.245*fade*(1-0.4*wet)*(1-pud);
tn.z=sqrt(saturate(1-dot(tn.xy,tn.xy)));
Nrm=float4(T*tn.x+vd*tn.y+Nn*tn.z,saturate((1-0.4*groove)*(1+(M3.b-0.5)*0.12)));
return float4(a,r);
"""

if __name__ != '__main__' or True:
    try:
        P = '/Game/Duvar/Tas/'
        sc = dict(Tile=240.0, Parlaklik=0.95, Islaklik=0.4, Birikinti=1.0, DerzGen=2.0, PlakaBoyu=60.0,
                  Tip=0.0, SoilEsik=0.35, ZK0=351.7, ZK1=644.7)
        vc = dict(Ton=(0.97, 0.96, 0.90, 1.0))
        tx = dict(TC=('/Game/AmbientCG/Tiles140/T_Tiles140_Color', SC),
                  TN=('/Game/AmbientCG/Tiles140/T_Tiles140_NormalGL', SN),
                  TR=('/Game/AmbientCG/Tiles140/T_Tiles140_Roughness', SL),
                  TH=('/Game/AmbientCG/Tiles140/T_Tiles140_Displacement', SL))
        m = build('/Game/Mahzen/Materyal/M_Mahzen_Zemin', ZEM, sc, vc, tx)
        print('zemin', istatistik(m))
    except Exception:
        traceback.print_exc()
