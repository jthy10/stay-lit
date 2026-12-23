import unreal as u
m=u.MaterialEditingLibrary
lib=u.EditorAssetLibrary
base='/Game/Night'
name='M_Drizzle'
mat=lib.load_asset(base+'/'+name) if lib.does_asset_exist(base+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,base,u.Material,u.MaterialFactoryNew())
m.delete_all_material_expressions(mat)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
def node(cls,x,y):return m.create_material_expression(mat,cls,x,y)
vc=node(u.MaterialExpressionVertexColor,-920,140)
tm=node(u.MaterialExpressionTime,-920,-115)
uv=node(u.MaterialExpressionTextureCoordinate,-920,380)
dp=node(u.MaterialExpressionPixelDepth,-920,520)
def custom(prop,code,y,kind,depth=False):
    a=node(u.MaterialExpressionCustom,-370,y)
    a.set_editor_property('code',code)
    a.set_editor_property('output_type',kind)
    data=[]
    for pin in ['Drop','TickSeconds','Coords']+(['Depth'] if depth else []):
        b=u.CustomInput()
        b.set_editor_property('input_name',pin)
        data.append(b)
    a.set_editor_property('inputs',data)
    for n,pin in zip([vc,tm,uv]+([dp] if depth else []),['Drop','TickSeconds','Coords','Depth']):
        assert m.connect_material_expressions(n,'',a,pin)
    assert m.connect_material_property(a,'',getattr(u.MaterialProperty,'MP_'+prop))
custom('WORLD_POSITION_OFFSET',"""float t=frac(TickSeconds*(0.85+Drop.g*.62)+Drop.r)-.5;
if(Drop.b<.1)return float3(0,0,0);
return t*float3(122,53,-870);""",350,u.CustomMaterialOutputType.CMOT_FLOAT3)
custom('EMISSIVE_COLOR',"""float t=frac(TickSeconds*(0.85+Drop.g*.62)+Drop.r);
float s=saturate(1-abs(Coords.x*2-1));
float h=saturate(1-abs(Coords.y*2-1));
float a=(Drop.b<.1)?max(0,1-abs(Coords.y-t)*7)*(1-t)*.15:(.12+.38*Drop.b)*s*h;
// Drops right against the lens are out of focus, so they fade away instead of glowing.
a*=smoothstep(90,420,Depth)*.34;
return a*float3(.60,.68,.80);""",-75,u.CustomMaterialOutputType.CMOT_FLOAT3,True)
lib.save_loaded_asset(mat)
u.log('DRIZZLE_OK')
