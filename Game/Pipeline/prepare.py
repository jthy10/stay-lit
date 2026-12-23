import unreal as u, os
u.log("STAYLIT READY")
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
m=u.MaterialEditingLibrary
base='/Game/Night'
for name in ['district','infected','ridge','grain','report0','report1','report2','report3','weather']:
    if lib.does_asset_exist(base+'/'+name):continue
    task=u.AssetImportTask()
    task.filename='D:/StayLitUE/Art/'+name+('.wav' if name.startswith('report') or name=='weather' else '.png')
    task.destination_path=base
    task.automated=True
    task.save=True
    tools.import_asset_tasks([task])
for name in ['Base','Wet','Glow','Skin','Road','Sky','Steel']:
    if lib.does_asset_exist(base+'/M_'+name):continue
    mat=tools.create_asset('M_'+name,base,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('two_sided',True)
    def node(cls,x,y):
        return m.create_material_expression(mat,cls,x,y)
    def wire(a,b,pin):m.connect_material_expressions(a,'',b,pin)
    def socket(n,label):m.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+label))
    def scalar(v,x=-230,y=440):
        n=node(u.MaterialExpressionConstant,x,y)
        n.set_editor_property('r',v)
        return n
    col=node(u.MaterialExpressionVertexColor,-900,0)
    if name in ['Sky','Skin','Road','Steel','Wet']:
        tex=node(u.MaterialExpressionTextureSample,-850,180)
        tex.set_editor_property('texture',lib.load_asset(base+'/'+dict(Sky='ridge',Skin='infected',Road='district',Steel='district',Wet='district')[name]))
        a=node(u.MaterialExpressionMultiply,-540,0)
        wire(col,a,'A');wire(tex,a,'B');col=a
    if name in ['Glow','Sky']:
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        a=node(u.MaterialExpressionMultiply,-260,0)
        wire(col,a,'A');wire(scalar(4.8 if name=='Glow' else 1.2,-490,320),a,'B');socket(a,'EMISSIVE_COLOR')
    else:
        socket(col,'BASE_COLOR')
        socket(scalar(dict(Wet=.118,Base=.4,Road=.43,Skin=.61,Steel=.32)[name]),'ROUGHNESS')
        if name in ['Steel','Wet']:socket(scalar(.42 if name=='Steel' else .22,-240,540),'METALLIC')

    lib.save_loaded_asset(mat)
if not lib.does_asset_exist('/Game/Night/DriveIn'):
    sub=u.get_editor_subsystem(u.LevelEditorSubsystem)
    sub.new_level('/Game/Night/DriveIn')
    sub.save_current_level()
u.log('STAYLIT MATERIALS COMPLETE')

