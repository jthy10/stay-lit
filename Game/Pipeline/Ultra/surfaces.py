import unreal as u,os
root=os.path.dirname(os.path.abspath(__file__))
m=u.MaterialEditingLibrary
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
base='/Game/Night'
for name in ['street','patient','patina']:
    if lib.does_asset_exist(base+'/'+name):continue
    t=u.AssetImportTask()
    t.filename=os.path.join(root,name+'.png')
    t.destination_path=base
    t.automated=True
    t.save=True
    tools.import_asset_tasks([t])
    asset=lib.load_asset(base+'/'+name)
    asset.set_editor_property('never_stream',True)
    lib.save_loaded_asset(asset)
for name,source,r,metal,bump,gain in [
 ('Patient','patient',.58,.0,.09,1.32),('Foundry','patina',.38,.65,.039,1.15),
 ('Canvas','patina',.7,.02,.11,1.22),('Frontage','street',.54,.04,1.2,1.25),
 ('Oxide','patina',.48,.23,.29,1.28),('Macadam','district',.32,.07,.55,1.0),
 ('Rain','district',.145,.14,.095,.88)]:
    mat=lib.load_asset(base+'/M_'+name) if lib.does_asset_exist(base+'/M_'+name) else tools.create_asset('M_'+name,base,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('two_sided',True)
    mat.set_editor_property('tangent_space_normal',False)
    m.delete_all_material_expressions(mat)
    def node(cls,x,y):return m.create_material_expression(mat,cls,x,y)
    def wire(a,b,pin):assert m.connect_material_expressions(a,'',b,pin),pin
    def socket(n,label):assert m.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+label)),label
    def scalar(v,x,y):
        n=node(u.MaterialExpressionConstant,x,y)
        n.set_editor_property('r',v)
        return n
    def mul(a,b,x,y):
        p=node(u.MaterialExpressionMultiply,x,y)
        wire(a,p,'A');wire(b,p,'B')
        return p
    def shader(code,label,typ,y):
        p=node(u.MaterialExpressionCustom,-390,y)
        p.set_editor_property('description',label)
        p.set_editor_property('code',code)
        p.set_editor_property('output_type',typ)
        data=u.CustomInput()
        data.set_editor_property('input_name','SurfaceRGB')
        p.set_editor_property('inputs',[data])
        wire(tex,p,'SurfaceRGB')
        return p
    tex=node(u.MaterialExpressionTextureSample,-1070,70)
    tex.set_editor_property('texture',lib.load_asset(base+'/'+source))
    vc=node(u.MaterialExpressionVertexColor,-940,-260)
    socket(mul(mul(tex,vc,-645,-170),scalar(gain,-630,-10),-340,-170),'BASE_COLOR')
    socket(scalar(metal,-220,0),'METALLIC')
    socket(shader('return clamp('+str(r)+' + (0.25-dot(SurfaceRGB,float3(.3,.59,.11)))*0.44,0.10,0.92);','Oil and wear',u.CustomMaterialOutputType.CMOT_FLOAT1,180),'ROUGHNESS')
    code="""float3 P=GetTranslatedWorldPosition(Parameters);
float3 N=normalize(Parameters.TangentToWorld[2]);
float3 dx=ddx(P),dy=ddy(P);
float h=dot(SurfaceRGB,float3(.299,.587,.114));
float3 R=cross(dy,N),S=cross(N,dx);
float det=dot(dx,R);
float3 grad=sign(det)*(ddx(h)*R+ddy(h)*S)/max(abs(det),0.00001);
return normalize(N-grad*min(STRENGTH,0.48/max(length(grad),0.0001)));"""
    socket(shader(code.replace('STRENGTH',str(bump)),'Surface relief',u.CustomMaterialOutputType.CMOT_FLOAT3,355),'NORMAL')
    lib.save_loaded_asset(mat)
u.log('ULTRA_SURFACES_OK')
