"""Build M_Heat, the shimmer of hot air over a fire. High and Ultra only, and only once this has been run: without it nothing shimmers.

Run from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file>
"""
import unreal as ue

BASE, NAME = "/Game/Night/Bodycam", "M_Heat"
LIB, EDIT = ue.EditorAssetLibrary, ue.MaterialEditingLibrary
path = BASE + "/" + NAME
mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset(NAME, BASE, ue.Material, ue.MaterialFactoryNew())
EDIT.delete_all_material_expressions(mat)
mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("refraction_method", ue.RefractionMode.RM_2D_OFFSET)

def node(cls, **props):
    result = EDIT.create_material_expression(mat, cls, 0, 0)
    for key, value in props.items():
        result.set_editor_property(key, value)
    return result

def custom(code, sources, target, kind):
    result = node(ue.MaterialExpressionCustom, code=code, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind)))
    pins = []
    for key in sources:
        pin = ue.CustomInput(); pin.set_editor_property("input_name", key); pins.append(pin)
    result.set_editor_property("inputs", pins)
    for key, source in sources.items():
        if not EDIT.connect_material_expressions(source, "", result, key): raise RuntimeError("Cannot connect " + key)
    if not EDIT.connect_material_property(result, "", getattr(ue.MaterialProperty, "MP_" + target)): raise RuntimeError("Cannot connect " + target)

# Two layers of noise rising at different speeds, strongest above the flames and gone at the edges of the card. Amount is set by Fire.inl.
custom("""
struct FN {float H(float2 p){float3 q=frac(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
 float V(float2 p){float2 c=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H(c),H(c+float2(1,0)),f.x),lerp(H(c+float2(0,1)),H(c+1),f.x),f.y);}} n;
float2 q=UV*2-1;float where=smoothstep(1,.35,abs(q.x))*smoothstep(1,.45,abs(q.y));
float2 a=UV*float2(9,6)+float2(0,T*2.6),b=UV*float2(21,13)+float2(3,T*4.4);
return (float2(n.V(a),n.V(a+17))-.5+.5*(float2(n.V(b),n.V(b+29))-.5))*.011*where*Amount;
""", {"UV": node(ue.MaterialExpressionTextureCoordinate), "T": node(ue.MaterialExpressionTime), "Amount": node(ue.MaterialExpressionScalarParameter, parameter_name="Amount", default_value=1.0)}, "REFRACTION", 2)
for value, target in ((0.0, "OPACITY"), (0.0, "EMISSIVE_COLOR")):
    if not EDIT.connect_material_property(node(ue.MaterialExpressionConstant, r=value), "", getattr(ue.MaterialProperty, "MP_" + target)): raise RuntimeError(target)
EDIT.recompile_material(mat)
LIB.save_loaded_asset(mat)
ue.log("HEAT COMPLETE")
