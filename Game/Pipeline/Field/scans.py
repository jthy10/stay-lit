import unreal as u, os
root=os.path.dirname(os.path.abspath(__file__))
base='/Game/Night'
m=u.MaterialEditingLibrary
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def tex(name,filename,mode):
    if not lib.does_asset_exist(base+'/'+name):
        t=u.AssetImportTask()
        import shutil
        os.makedirs(os.path.join(root,"cache"),exist_ok=True)
        target=os.path.join(root,"cache",name+".jpg")
        shutil.copyfile(os.path.join(root,filename),target)
        t.filename=target
        t.destination_path=base
        t.destination_name=name
        t.automated=True
        t.save=True
        tools.import_asset_tasks([t])
    asset=lib.load_asset(base+'/'+name)
    if not asset:raise ValueError(filename)
    if mode=='normal':
        asset.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        asset.set_editor_property('flip_green_channel','nor_gl' in filename)
    if mode=='mask':asset.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    asset.set_editor_property('srgb',mode=='color')
    asset.set_editor_property('never_stream',True)
    lib.save_loaded_asset(asset)
    return asset
for name,key in [('Pavement','asphalt'),('Weapon','metal'),('Wear','wear'),('Stump','dead_tree_trunk_02'),('Granite','coast_land_rocks_02'),('Ammo','old_military_crate'),('Barrier','concrete_road_barrier'),('Tyre','old_tyre')]:
    path=base+'/M_'+name
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('M_'+name,base,u.Material,u.MaterialFactoryNew())
    m.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided',True)
    def pin(a,b,label,out=''):assert m.connect_material_expressions(a,out,b,label)
    def prop(a,label,out=''):assert m.connect_material_property(a,out,getattr(u.MaterialProperty,'MP_'+label))
    def node(cls,x,y):return m.create_material_expression(mat,cls,x,y)
    def scalar(v):
        n=node(u.MaterialExpressionConstant,-510,540);n.set_editor_property('r',v);return n
    def mul(a,b,out=''):
        n=node(u.MaterialExpressionMultiply,-250,0 if not out else 440)
        pin(a,n,'A',out);pin(b,n,'B');return n
    inputs=[]
    for i,(suf,mode,samp) in enumerate([('diff','color','COLOR'),('nor_gl','normal','NORMAL'),('arm','mask','MASKS')]):
        fn=key+['','DX','ARM'][i]+'.jpg' if '_' not in key else key+'/textures/'+key+'_'+suf+'_1k.jpg'
        asset=tex('T_'+name+'_'+suf,fn,mode)
        sample=node(u.MaterialExpressionTextureSample,-1020,320*i)
        sample.set_editor_property('texture',asset)
        sample.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+samp))
        inputs.append(sample)
    diff,norm,arm=inputs
    prop(mul(diff,node(u.MaterialExpressionVertexColor,-640,-180)),'BASE_COLOR')
    prop(norm,'NORMAL')
    prop(arm,'AMBIENT_OCCLUSION','R')
    prop(mul(arm,scalar(.38 if key=='asphalt' else .77 if key in ['metal','wear'] else .95),'G'),'ROUGHNESS')
    if key=='metal':prop(scalar(.68),'METALLIC')
    else:prop(arm,'METALLIC','B')
    lib.save_loaded_asset(mat)
    u.log_warning('SURFACE '+name)

