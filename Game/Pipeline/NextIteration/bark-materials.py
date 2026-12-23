"""Create explicit PBR trunk and branch materials for instanced Nanite pines."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
base='/Game/Night/NextIteration/Pines'

def make_material(variant,part):
    twig=part=='branch'
    name='M_ScannedPine_'+part+('_'+variant if part=='trunk' else '')
    mat=lib.load_asset(base+'/'+name) if lib.does_asset_exist(base+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,base,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided',True)
    c_trunk=variant=='c' and part=='trunk'
    tex_part='trunk_'+variant if part=='trunk' and not c_trunk else 'bark'
    for index,(suffix,sampler,prop,output) in enumerate((
        ('diff',u.MaterialSamplerType.SAMPLERTYPE_COLOR,u.MaterialProperty.MP_BASE_COLOR,'RGB'),
        ('nor_gl',u.MaterialSamplerType.SAMPLERTYPE_NORMAL,u.MaterialProperty.MP_NORMAL,'RGB'),
        ('rough',u.MaterialSamplerType.SAMPLERTYPE_MASKS,u.MaterialProperty.MP_ROUGHNESS,'G'),
    )):
        tex_name='pine_tree_01_'+tex_part+'_'+suffix+('1' if twig or c_trunk else '')
        tex=lib.load_asset(base+'/Pine_'+variant+'/Textures/'+tex_name)
        if not tex: raise RuntimeError('Missing scan '+tex_name)
        tex.set_editor_property('srgb',suffix=='diff')
        if suffix=='nor_gl': tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        elif suffix=='rough': tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
        lib.save_loaded_asset(tex)
        expression=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-600,300*index)
        expression.set_editor_property('texture',tex)
        expression.set_editor_property('sampler_type',sampler)
        if part=='bark' or c_trunk:
            coord=edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-1100,300*index)
            coord.set_editor_property('u_tiling',1.4 if c_trunk else 1.2)
            coord.set_editor_property('v_tiling',1.4 if c_trunk else .1)
            offset=edit.create_material_expression(mat,u.MaterialExpressionConstant2Vector,-1100,300*index+100)
            offset.set_editor_property('r',0.0)
            offset.set_editor_property('g',-.4 if c_trunk else .9)
            add=edit.create_material_expression(mat,u.MaterialExpressionAdd,-900,300*index)
            edit.connect_material_expressions(coord,'',add,'A')
            edit.connect_material_expressions(offset,'',add,'B')
            edit.connect_material_expressions(add,'',expression,'Coordinates')
        if not edit.connect_material_property(expression,output,prop): raise RuntimeError('Pine material input '+str(prop))
    for usage in (u.MaterialUsage.MATUSAGE_NANITE,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES):
        if not edit.has_material_usage(mat,usage):
            try: edit.set_base_material_usage(mat,usage,True)
            except RuntimeError:
                if not edit.has_material_usage(mat,usage): raise
        if not edit.has_material_usage(mat,usage): raise RuntimeError('Missing bark shader permutation')
    lib.save_loaded_asset(mat)
    return mat

bark=make_material('a','bark')
branch=make_material('a','branch')
for variant in 'abc':
    mesh=lib.load_asset(base+'/Pine_'+variant)
    trunk=make_material(variant,'trunk')
    for index,slot in enumerate(mesh.get_editor_property('static_materials')):
        name=slot.material_interface.get_name()
        if 'dead_branches' in name or name=='M_ScannedPine_branch': mesh.set_material(index,branch)
        elif 'trunk_' in name: mesh.set_material(index,trunk)
        elif 'bark' in name: mesh.set_material(index,bark)
    lib.save_loaded_asset(mesh)
    u.log('PINE BARK READY '+variant)
u.log('PINE BARK COMPLETE')
