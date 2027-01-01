import traceback, sys
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)) if '__file__' in globals() else '.')
import importlib, mz_ortak
importlib.reload(mz_ortak)
from mz_ortak import *
SC = u.MaterialSamplerType.SAMPLERTYPE_COLOR
SN = u.MaterialSamplerType.SAMPLERTYPE_NORMAL
SL = u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR

TAV = ORTAK + r"""
float3 a=Texture2DSample(TC,TCSampler,uv).rgb*Parlaklik*Ton.rgb;
a*=(1+(M1.r-0.5)*0.24)*(1+(M2.g-0.5)*0.2);
float stain=saturate((M1.g*0.6+M2.r*0.4-(1-Islaklik*0.6))*6);
float ring=saturate(stain*(1-stain)*4);
a*=1-0.3*stain-0.2*ring;
a*=1-Is*0.5*saturate((M1.b-0.5)*2.5);
a*=1+(M3.r-0.5)*0.08*fade;
a=clamp(a,0.008,0.45);
float r=Texture2DSample(TR,TRSampler,uv).r;
r=max(r,0.8)+(M3.g-0.5)*0.16*fade;
r=clamp(r*(1-0.3*stain),0.05,1);
float3 tn; tn.xy=Texture2DSample(TN,TNSampler,uv).rg*2-1; tn.y=-tn.y;
tn.xy+=(M3.rg-0.5)*0.245*fade;
tn.z=sqrt(saturate(1-dot(tn.xy,tn.xy)));
Nrm=float4(T*tn.x+vd*tn.y+Nn*tn.z,saturate((1-0.3*stain)*(1+(M3.b-0.5)*0.12)));
return float4(a,r);
"""
try:
    sc = dict(Tile=300.0, Parlaklik=0.09, Islaklik=0.5, Is=0.5, Tip=0.0, ZK0=351.7, ZK1=644.7)
    vc = dict(Ton=(0.97, 0.96, 0.90, 1.0))
    tx = dict(TC=('/Game/AmbientCG/Plaster003/T_Plaster003_Color', SC),
              TN=('/Game/AmbientCG/Plaster003/T_Plaster003_NormalGL', SN),
              TR=('/Game/AmbientCG/Plaster003/T_Plaster003_Roughness', SL))
    m = build('/Game/Mahzen/Materyal/M_Mahzen_Tavan', TAV, sc, vc, tx)
    print('tavan', istatistik(m))
except Exception:
    traceback.print_exc()
