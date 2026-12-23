"""Import the new licensed surface library and preserve the production source rig."""
import unreal as u
import os

root=os.path.dirname(os.path.abspath(__file__))
base="/Game/Night/NextIteration"
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary

def texture(asset, map_name, mode):
    name="T_"+asset+"_"+map_name
    path=base+"/"+name
    if not lib.does_asset_exist(path):
        task=u.AssetImportTask()
        task.filename=os.path.join(root,"Scans",asset,map_name+".jpg")
        task.destination_path=base
        task.destination_name=name
        task.automated=True
        task.save=True
        tools.import_asset_tasks([task])
    tex=lib.load_asset(path)
    tex.set_editor_property("compression_settings",mode)
    tex.set_editor_property("srgb",map_name=="Diffuse")
    tex.set_editor_property("never_stream",False)
    lib.save_loaded_asset(tex)
    return tex

lib.make_directory(base)
for asset in ("weathered_planks","weathered_peeling_timber","wood_planks","pine_bark","forrest_ground_03","worn_asphalt"):
    name="M_"+asset
    path=base+"/"+name
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,base,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    mat.set_editor_property("two_sided",True)
    for i,(key,mode,sampler,props) in enumerate((
        ("Diffuse",u.TextureCompressionSettings.TC_DEFAULT,u.MaterialSamplerType.SAMPLERTYPE_COLOR,[("","BASE_COLOR")]),
        ("nor_dx",u.TextureCompressionSettings.TC_NORMALMAP,u.MaterialSamplerType.SAMPLERTYPE_NORMAL,[("","NORMAL")]),
        ("arm",u.TextureCompressionSettings.TC_MASKS,u.MaterialSamplerType.SAMPLERTYPE_MASKS,[("R","AMBIENT_OCCLUSION"),("G","ROUGHNESS"),("B","METALLIC")]),
        ("Displacement",u.TextureCompressionSettings.TC_GRAYSCALE,u.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE,[])
    )):
        tex=texture(asset,key,mode)
        if not props:
            continue
        expr=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-700,300*i)
        expr.set_editor_property("texture",tex)
        expr.set_editor_property("sampler_type",sampler)
        for output,prop in props:
            if not edit.connect_material_property(expr,output,getattr(u.MaterialProperty,"MP_"+prop)):
                raise RuntimeError("Material input "+prop)
    usage=u.MaterialUsage.MATUSAGE_NANITE
    if not edit.has_material_usage(mat,usage):
        try: edit.set_base_material_usage(mat,usage,True)
        except RuntimeError:
            if not edit.has_material_usage(mat,usage): raise
    lib.save_loaded_asset(mat)
    u.log("NEXT SURFACE READY "+asset)

rig_source=os.environ.get("STAYLIT_RIG_SOURCE")
if rig_source:
    target=base+"/CharacterSource"
    lib.make_directory(target)
    for filename in ("Body.fbx","Face.fbx"):
        task=u.AssetImportTask()
        task.filename=os.path.join(rig_source,filename)
        task.destination_path=target
        task.destination_name="Source_"+os.path.splitext(filename)[0]
        task.automated=True
        task.save=True
        options=u.FbxImportUI()
        options.set_editor_property("automated_import_should_detect_type",False)
        options.set_editor_property("mesh_type_to_import",u.FBXImportType.FBXIT_SKELETAL_MESH)
        options.set_editor_property("import_as_skeletal",True)
        options.set_editor_property("import_animations",False)
        options.set_editor_property("import_materials",False)
        options.set_editor_property("import_textures",False)
        task.options=options
        tools.import_asset_tasks([task])
        meshes=[lib.load_asset(x) for x in task.imported_object_paths]
        if not any(isinstance(m,u.SkeletalMesh) for m in meshes):
            raise RuntimeError("Skeletal import failed: "+filename)
        u.log("NEXT SOURCE RIG READY "+filename)
u.log("NEXT ITERATION SOURCES COMPLETE")
