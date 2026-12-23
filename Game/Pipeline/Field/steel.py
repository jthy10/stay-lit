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
for name,key in [('Polymer','cz0'),('Slide','cz1'),('Carbine','long0')]:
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
    asset=tex('T_'+name,key+'.jpg','color')
    asset.set_editor_property('max_texture_size',4096)
    lib.save_loaded_asset(asset)
    sample=node(u.MaterialExpressionTextureSample,-800,0)
    sample.set_editor_property('texture',asset)
    prop(mul(sample,node(u.MaterialExpressionVertexColor,-640,-180)),'BASE_COLOR')
    prop(scalar(.36 if key=='cz1' else .57),'ROUGHNESS')
    prop(scalar(.52 if key=='cz1' else .18),'METALLIC')
    lib.save_loaded_asset(mat)
    u.log_warning('SURFACE '+name)
