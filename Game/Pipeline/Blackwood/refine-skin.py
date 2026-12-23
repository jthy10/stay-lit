"""Limit infected subsurface scattering to skin and add a wet-eye roughness mask."""
import unreal as ue

LIB=ue.EditorAssetLibrary
EDIT=ue.MaterialEditingLibrary
mat=LIB.load_asset("/Game/Night/Blackwood/M_Skin")
if not mat:
    raise RuntimeError("Missing Blackwood skin material")

def node(cls,x,y):
    return EDIT.create_material_expression(mat,cls,x,y)

def wire(a,b,pin,output=""):
    if not EDIT.connect_material_expressions(a,output,b,pin):
        raise RuntimeError("Unable to connect "+pin)

def prop(a,property_name,output=""):
    if not EDIT.connect_material_property(a,output,getattr(ue.MaterialProperty,"MP_"+property_name)):
        raise RuntimeError("Unable to connect "+property_name)

def scalar(value,x,y):
    result=node(ue.MaterialExpressionConstant,x,y)
    result.set_editor_property("r",value)
    return result

def refine():
    current=EDIT.get_material_property_input_node(mat,ue.MaterialProperty.MP_ROUGHNESS)
    if current and current.get_editor_property("desc")=="Blackwood wet eyes":
        ue.log("BLACKWOOD SKIN AND WET EYES ALREADY PRESENT")
        return
    uv=node(ue.MaterialExpressionTextureCoordinate,-1150,910)
    mask=node(ue.MaterialExpressionCustom,-940,910)
    mask.set_editor_property("description","Patient atlas: skin and four eye regions")
    mask.set_editor_property("output_type",ue.CustomMaterialOutputType.CMOT_FLOAT2)
    uv_input=ue.CustomInput()
    uv_input.set_editor_property("input_name","UV")
    mask.set_editor_property("inputs",[uv_input])
    wire(uv,mask,"UV")
    mask.set_editor_property("code","""
    float2 size=float2(.021,.014);
    float a=length((UV-float2(.177,.159))/size);
    float b=length((UV-float2(.328,.158))/size);
    float c=length((UV-float2(.695,.176))/size);
    float d=length((UV-float2(.827,.175))/size);
    float eye=1-smoothstep(.68,1.15,min(min(a,b),min(c,d)));
    float skin=(1-smoothstep(.493,.502,UV.y))*(1-eye);
    return float2(skin,eye);
    """)
    skin=node(ue.MaterialExpressionComponentMask,-700,910)
    for channel in ("r","g","b","a"):
        skin.set_editor_property(channel,channel=="r")
    wire(mask,skin,"Input")
    eyes=node(ue.MaterialExpressionComponentMask,-700,1100)
    for channel in ("r","g","b","a"):
        eyes.set_editor_property(channel,channel=="g")
    wire(mask,eyes,"Input")
    color=node(ue.MaterialExpressionConstant3Vector,-700,760)
    color.set_editor_property("constant",ue.LinearColor(.16,.045,.025,1))
    sss=node(ue.MaterialExpressionMultiply,-450,860)
    wire(color,sss,"A")
    wire(skin,sss,"B")
    prop(sss,"SUBSURFACE_COLOR")
    opacity=node(ue.MaterialExpressionLinearInterpolate,-450,1040)
    wire(scalar(1,-680,1250),opacity,"A")
    wire(scalar(.58,-680,1320),opacity,"B")
    wire(skin,opacity,"Alpha")
    prop(opacity,"OPACITY")
    original=EDIT.get_material_property_input_node(mat,ue.MaterialProperty.MP_ROUGHNESS)
    output=EDIT.get_material_property_input_node_output_name(mat,ue.MaterialProperty.MP_ROUGHNESS)
    roughness=node(ue.MaterialExpressionLinearInterpolate,-300,1190)
    roughness.set_editor_property("desc","Blackwood wet eyes")
    wire(original,roughness,"A",output)
    wire(scalar(.105,-550,1260),roughness,"B")
    wire(eyes,roughness,"Alpha")
    prop(roughness,"ROUGHNESS")
    specular=node(ue.MaterialExpressionLinearInterpolate,-270,1380)
    wire(scalar(.42,-540,1370),specular,"A")
    wire(scalar(.66,-540,1460),specular,"B")
    wire(eyes,specular,"Alpha")
    prop(specular,"SPECULAR")
    LIB.save_loaded_asset(mat)
    ue.log("BLACKWOOD SKIN AND WET EYES COMPLETE")

refine()
