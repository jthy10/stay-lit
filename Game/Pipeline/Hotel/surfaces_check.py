"""Every surface as a plain pixel shader, to find errors and count instructions without Unreal.  python -I surfaces_check.py <output folder>   then run check.cmd there (with dxc.exe, fxc.exe and their three libraries from the Windows SDK in it)."""
import os, sys
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "surfaces_code.py"), encoding="utf8").read())
os.makedirs(sys.argv[1], exist_ok=True)
TOP = """#define BRANCH [branch]
struct FView{float4x4 ViewToClip;float4 ViewSizeAndInvSize;float3 ViewRight;float3 ViewUp;float MaterialTextureMipBias;};
cbuffer C{FView View;float Rain0,Time0;};static FView ResolvedView=View;
"""
for n, (maps, code) in S.items():
    m = maps.split(); args = "".join(",Texture2D %s,SamplerState %sSampler" % (k, k) for k in m); give = "".join(",g%s,s0" % k for k in m)
    t = TOP + "SamplerState s0;" + "".join("Texture2D g%s;" % k for k in m) + "\nfloat3 Look(float3 T,float A,float3 P,float3 N,float3 V,float Depth,float Rain,float Time%s,inout float Rough,inout float Metal,inout float Spec,inout float3 Emit,inout float Opac,inout float3 Nrm){\n" % args
    t += LIB_HLSL + HEAD_HLSL + START + code + END + "\n}\nstruct I{float4 p:SV_Position;float4 T:COLOR0;float3 P:TEXCOORD0;float3 N:TEXCOORD1;float3 V:TEXCOORD2;float D:TEXCOORD3;};struct O{float4 a:SV_Target0;float4 b:SV_Target1;float4 c:SV_Target2;};\n"
    t += "O main(I i){O o;float r=0,me=0,s=0,op=0;float3 e=0,nn=0;o.a.rgb=Look(i.T.rgb,i.T.a,i.P,i.N,i.V,i.D,Rain0,Time0%s,r,me,s,e,op,nn);o.a.a=r;o.b=float4(nn,me);o.c=float4(e,s*op);return o;}\n" % give
    open(os.path.join(sys.argv[1], n + ".hlsl"), "w").write(t)
open(os.path.join(sys.argv[1], "check.cmd"), "w").write("@echo off\r\ncd /d %~dp0\r\n" + "".join('echo == %s\r\ndxc.exe -nologo -HV 2021 -T ps_6_6 -E main %s.hlsl -Fo %s.dxil 2>&1 | findstr /i "error"\r\nfxc.exe /nologo /T ps_5_0 /E main %s.hlsl /Fc %s.txt >%s.log 2>&1\r\nfindstr /i "error" %s.log\r\nfindstr /c:"instruction slots" %s.txt\r\nfindstr /c:"sample_d" %s.txt | find /c "sample"\r\n' % ((n,) * 9) for n in S)); print(len(S), "written")
