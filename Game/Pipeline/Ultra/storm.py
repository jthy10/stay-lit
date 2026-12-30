"""Rain and lightning for Blackridge. M_Downpour is lit, so lamps, torches and lightning all show it;
M_Bolt is the stroke itself, drawn over the fog. Geometry comes from Storm.inl."""
import unreal as u
m = u.MaterialEditingLibrary; lib = u.EditorAssetLibrary; base = '/Game/Night/Surface'
def fresh(name):
    p = base + '/' + name
    mat = lib.load_asset(p) if lib.does_asset_exist(p) else u.AssetToolsHelpers.get_asset_tools().create_asset(name, base, u.Material, u.MaterialFactoryNew())
    m.delete_all_material_expressions(mat); mat.set_editor_property('two_sided', True); return mat
def node(mat, cls, x, y): return m.create_material_expression(mat, cls, x, y)
def scalar(mat, name, v, x, y):
    n = node(mat, u.MaterialExpressionScalarParameter, x, y); n.set_editor_property('parameter_name', name); n.set_editor_property('default_value', v); return n
def custom(mat, prop, code, kind, pins, y):
    a = node(mat, u.MaterialExpressionCustom, -370, y); a.set_editor_property('code', code); a.set_editor_property('output_type', kind); data = []
    for name, _ in pins: b = u.CustomInput(); b.set_editor_property('input_name', name); data.append(b)
    a.set_editor_property('inputs', data)
    for name, n in pins: assert m.connect_material_expressions(n, '', a, name), name
    assert m.connect_material_property(a, '', getattr(u.MaterialProperty, 'MP_' + prop)), prop
F1, F3 = u.CustomMaterialOutputType.CMOT_FLOAT1, u.CustomMaterialOutputType.CMOT_FLOAT3

mat = fresh('M_Downpour'); mat.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT); mat.set_editor_property('shading_model', u.MaterialShadingModel.MSM_DEFAULT_LIT)
mat.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
vc = node(mat, u.MaterialExpressionVertexColor, -920, 140); tm = node(mat, u.MaterialExpressionTime, -920, -115); uv = node(mat, u.MaterialExpressionTextureCoordinate, -920, 380); dp = node(mat, u.MaterialExpressionPixelDepth, -920, 520)
flash = scalar(mat, 'Flash', 0, -920, 640); near = scalar(mat, 'Near', 60, -920, 740); thick = scalar(mat, 'Thick', .5, -920, 840); glow = scalar(mat, 'Glow', .012, -920, 940); gust = scalar(mat, 'Gust', 1, -920, 1040)
# Blue below .1 is a ring on the ground, above it a falling streak.
custom(mat, 'WORLD_POSITION_OFFSET', """if(Drop.b<.1)return float3(0,0,0);
float t=frac(TickSeconds*(1.05+Drop.g*.5)+Drop.r)-.5;return t*float3(392,170,-1400);""", F3, [('Drop', vc), ('TickSeconds', tm)], 350)
custom(mat, 'OPACITY', """if(Drop.b<.1){float t=frac(TickSeconds*(1.5+Drop.g)+Drop.r);return max(0,1-abs(Coords.y-t)*6)*(1-t)*.42*smoothstep(60,200,Depth)*(1-smoothstep(1500,2300,Depth));}
float s=saturate(1-abs(Coords.x*2-1)),h=saturate(1-abs(Coords.y*2-1));
return saturate((.35+.65*Drop.b)*s*sqrt(h)*Thick*smoothstep(Near,Near*4,Depth));""", F1, [('Drop', vc), ('TickSeconds', tm), ('Coords', uv), ('Depth', dp), ('Near', near), ('Thick', thick)], 60)
custom(mat, 'BASE_COLOR', "return float3(.72,.80,.90);", F3, [('Drop', vc)], -260)
custom(mat, 'EMISSIVE_COLOR', "return float3(.60,.72,.95)*(Glow+Flash);", F3, [('Glow', glow), ('Flash', flash)], -75)
lib.save_loaded_asset(mat)

mat = fresh('M_Bolt'); mat.set_editor_property('blend_mode', u.BlendMode.BLEND_ADDITIVE); mat.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
for key in ('use_translucency_vertex_fog', 'apply_fogging'):
    try: mat.set_editor_property(key, False); print('fog off by', key); break
    except Exception as e: print(key, 'absent')
uv = node(mat, u.MaterialExpressionTextureCoordinate, -920, 380); power = scalar(mat, 'Power', 0, -920, 500); vc = node(mat, u.MaterialExpressionVertexColor, -920, 140)
custom(mat, 'EMISSIVE_COLOR', "float s=saturate(1-abs(Coords.x*2-1));return (pow(s,10)*float3(1,1,1)*26+pow(s,2.2)*float3(.42,.56,1)*2.2)*Power*Drop.r;", F3, [('Coords', uv), ('Power', power), ('Drop', vc)], 0)
lib.save_loaded_asset(mat)

# The sky itself, painted by ../Surface/storm-sky.cjs.
import os
t = u.AssetImportTask(); t.filename = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Surface', 'Maps', 'T_sky_storm.hdr'); t.destination_path = base; t.destination_name = 'T_sky_storm'
t.automated = t.replace_existing = t.save = True; u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); c = lib.load_asset(base + '/T_sky_storm'); assert isinstance(c, u.TextureCube), 'sky is not a cube'
c.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_HDR_COMPRESSED); c.set_editor_property('max_texture_size', 2048); c.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
lib.save_loaded_asset(c); print('STORM_OK')
