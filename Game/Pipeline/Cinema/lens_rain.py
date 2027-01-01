"""Rain on the lens of a cutscene camera: /Game/Night/Cinema/M_LensRain, one post process material, no files needed.
Drops that sit on the glass and dry, and a few that run down. Cinema.cpp sets Much (0 to 1) and Seconds (the scene's own time).
    ed2.sh py Cinema/lens_rain.py        ends with "LENS RAIN DONE"
"""
import unreal as ue
BASE, LIB, EDIT = "/Game/Night/Cinema", ue.EditorAssetLibrary, ue.MaterialEditingLibrary
LIB.make_directory(BASE)
path = BASE + "/M_LensRain"
mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset("M_LensRain", BASE, ue.Material, ue.MaterialFactoryNew())
EDIT.delete_all_material_expressions(mat)
mat.set_editor_property("material_domain", ue.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location", ue.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
def node(cls, **props):
    n = EDIT.create_material_expression(mat, cls, 0, 0)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n
code = """
struct FR {
 float3 At(FMaterialPixelParameters Q,float2 uv){return SceneTextureLookup(Q,ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv,14),14),14,true).rgb;}
 float2 H(float2 p){float3 q=frac(float3(p.xyx)*float3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return frac((q.xx+q.yz)*q.zy);}
 // one round drop: how it bends the picture (xy) and how much of it is here (z)
 float3 Drop(float2 d,float r){float k=length(d)/max(r,1e-4);if(k>=1)return 0;return float3(d/max(r,1e-4)*(.35+.65*k*k),smoothstep(1,.72,k));}
 float3 Sit(float2 p,float cell,float t,float much){float2 g=floor(p/cell),f=p/cell-g-.5,a=H(g),b=H(g+17.3);float life=frac(t*(.03+.04*b.x)+b.y);float2 c=H(g+floor(t*(.03+.04*b.x)+b.y)*3.7)-.5;
  float r=(.07+.17*a.y*a.y)*step(a.x,much*.6)*smoothstep(0,.02,life)*smoothstep(1,.6,life);float2 d=f-c*.5;d.x*=1.12;return Drop(d,r);}
 float3 Run(float2 p,float wide,float t,float much){float2 g=float2(floor(p.x/wide),0);float2 a=H(g+5.1),b=H(g+61.7);float on=step(a.x,much*.35);float s=t*(.10+.16*b.x)+b.y*7;float n=floor(s),y=frac(s);y=y*y*1.5-.15+.02*sin(t*3+a.y*9);
  float x=(g.x+.5+(H(g+n).x-.5)*.6)*wide+.006*sin(p.y*19+a.y*30);float2 d=float2(p.x-x,p.y-y);float r=(.010+.010*a.y)*on;float3 o=Drop(float2(d.x*1.25,d.y*.8),r);
  if(d.y<0&&d.y>-.5){float w=r*.42*(1+d.y*1.9);float bead=.55+.45*sin(p.y*230+a.y*40);float3 q=Drop(float2(d.x,0),w*bead);o+=q*float3(.7,.7,.75)*saturate(1+d.y*2);}return o;}
} R;
float2 uv=GetViewportUV(Parameters);
float4 size=GetSceneTextureViewSize(14);
float2 asp=float2(size.x/size.y,1),p=uv*asp;
float3 o=R.Sit(p,.050,Seconds,Much)+R.Sit(p+.31,.021,Seconds*1.3,Much)*.8+R.Sit(p+.77,.115,Seconds*.7,Much*.55)+R.Run(p,.13,Seconds,Much);
o.z=saturate(o.z);
float3 was=R.At(Parameters,uv);
if(o.z<=.002)return was;
// a drop is a small wide lens: the picture in it stands on its head
float2 to=uv-o.xy*float2(1/asp.x,1)*.085;
float3 c=(R.At(Parameters,to)*2+R.At(Parameters,to+float2(.004,0))+R.At(Parameters,to-float2(0,.006)))*.25;
float rim=dot(o.xy,o.xy);
c=c*(1.04-.45*rim)+.10*saturate(-o.y)*rim*(.3+was);
return lerp(was,c,o.z*.92);
"""
c = node(ue.MaterialExpressionCustom, code=code, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
sources = {"Scene": node(ue.MaterialExpressionSceneTexture, scene_texture_id=ue.SceneTextureId.PPI_POST_PROCESS_INPUT0)}
for k in ("Much", "Seconds"): sources[k] = node(ue.MaterialExpressionScalarParameter, parameter_name=k, default_value=0.0)
pins = []
for k in sources:
    pin = ue.CustomInput(); pin.set_editor_property("input_name", k); pins.append(pin)
c.set_editor_property("inputs", pins)
for k, s in sources.items():
    if not EDIT.connect_material_expressions(s, "", c, k): raise RuntimeError("Cannot connect " + k)
if not EDIT.connect_material_property(c, "", ue.MaterialProperty.MP_EMISSIVE_COLOR): raise RuntimeError("Cannot connect output")
EDIT.recompile_material(mat)
if not LIB.save_loaded_asset(mat, only_if_is_dirty=False): raise RuntimeError("Cannot save")
ue.log("LENS RAIN DONE")
