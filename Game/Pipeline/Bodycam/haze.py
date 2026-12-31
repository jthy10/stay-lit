"""Build M_Haze, what someone who breathed a bloater's smoke sees: soft, pale and double. Smoke.inl sets every value.

Run from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file>
"""
import unreal as ue

BASE, NAME = "/Game/Night/Bodycam", "M_Haze"
LIB, EDIT = ue.EditorAssetLibrary, ue.MaterialEditingLibrary
path = BASE + "/" + NAME
mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset(NAME, BASE, ue.Material, ue.MaterialFactoryNew())
EDIT.delete_all_material_expressions(mat)
mat.set_editor_property("material_domain", ue.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location", ue.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
mat.set_editor_property("blendable_priority", -1)  # before the lens

def node(cls, **props):
    result = EDIT.create_material_expression(mat, cls, 0, 0)
    for key, value in props.items():
        result.set_editor_property(key, value)
    return result

inputs = {"Scene": node(ue.MaterialExpressionSceneTexture, scene_texture_id=ue.SceneTextureId.PPI_POST_PROCESS_INPUT0)}
for key in ("Breath", "Soft", "ApartX", "ApartY"):
    inputs[key] = node(ue.MaterialExpressionScalarParameter, parameter_name=key, default_value=0.0)
code = """
struct FH {
 float3 At(FMaterialPixelParameters Q,float2 uv){return SceneTextureLookup(Q,ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv,14),14),14,true).rgb;}
 // Five taps, turned a little for the second eye so that the two fill each other's gaps.
 float3 Eye(FMaterialPixelParameters Q,float2 uv,float2 a,float2 b){return At(Q,uv)*.28+(At(Q,uv+a)+At(Q,uv-a)+At(Q,uv+b)+At(Q,uv-b))*.18;}
} H;
float2 uv=GetViewportUV(Parameters);
float4 size=GetSceneTextureViewSize(14);
float2 px=size.zw*Soft*size.y/1080,apart=float2(ApartX,ApartY)*.5,q=uv-.5;
float rim=saturate(dot(q,q)*2.6);
px*=1+1.6*rim;
float3 left=H.Eye(Parameters,uv-apart,px*float2(1,.35),px*float2(-.35,1)),right=H.Eye(Parameters,uv+apart,px*float2(.45,.9)*1.5,px*float2(-.9,.45)*1.5);
float3 c=lerp(left,right,.46);
// Washed out: less colour, less contrast, a sickly veil that is thicker towards the edges. The middle stays readable.
float grey=dot(c,float3(.3,.59,.11));
c=lerp(c,grey.xxx,.48*Breath);
c=lerp(c,float3(.33,.345,.235),Breath*(.13+.30*rim));
return saturate(c);
"""
custom = node(ue.MaterialExpressionCustom, code=code, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
pins = []
for key in inputs:
    pin = ue.CustomInput(); pin.set_editor_property("input_name", key); pins.append(pin)
custom.set_editor_property("inputs", pins)
for key, source in inputs.items():
    if not EDIT.connect_material_expressions(source, "", custom, key): raise RuntimeError("Cannot connect " + key)
if not EDIT.connect_material_property(custom, "", ue.MaterialProperty.MP_EMISSIVE_COLOR): raise RuntimeError("Cannot connect output")
LIB.save_loaded_asset(mat)
ue.log("HAZE COMPLETE")
