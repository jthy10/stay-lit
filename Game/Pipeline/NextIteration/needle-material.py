"""Build one explicit masked needle material with the scanned color, alpha, normal and roughness maps."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
base='/Game/Night/NextIteration/Pines'
name='M_PineNeedles'
mat=lib.load_asset(base+'/'+name) if lib.does_asset_exist(base+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,base,u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(mat)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('opacity_mask_clip_value',0.45)
for index,(suffix,sampler,props) in enumerate((
    ('diff',u.MaterialSamplerType.SAMPLERTYPE_COLOR,[('RGB',u.MaterialProperty.MP_BASE_COLOR),('A',u.MaterialProperty.MP_OPACITY_MASK)]),
    ('nor_gl',u.MaterialSamplerType.SAMPLERTYPE_NORMAL,[('RGB',u.MaterialProperty.MP_NORMAL)]),
    ('rough',u.MaterialSamplerType.SAMPLERTYPE_MASKS,[('G',u.MaterialProperty.MP_ROUGHNESS)]),
)):
    tex=lib.load_asset(base+'/Pine_a/Textures/pine_tree_01_twig_'+suffix)
    if not tex: raise RuntimeError('Pine needle texture missing '+suffix)
    if suffix=='diff':
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property('srgb',True)
        tex.set_editor_property('compression_no_alpha',False)
    elif suffix=='nor_gl':
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property('srgb',False)
    else:
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property('srgb',False)
    lib.save_loaded_asset(tex)
    expression=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-600,300*index)
    expression.set_editor_property('texture',tex)
    expression.set_editor_property('sampler_type',sampler)
    for output,prop in props:
        if not edit.connect_material_property(expression,output,prop): raise RuntimeError('Needle material input '+str(prop))
for usage in (u.MaterialUsage.MATUSAGE_NANITE,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES):
    if not edit.has_material_usage(mat,usage):
        try: edit.set_base_material_usage(mat,usage,True)
        except RuntimeError:
            if not edit.has_material_usage(mat,usage): raise
    if not edit.has_material_usage(mat,usage): raise RuntimeError('Missing needle shader permutation')
lib.save_loaded_asset(mat)
for variant in 'abc':
    mesh=lib.load_asset(base+'/Pine_'+variant)
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        if 'twig' in slot.material_interface.get_name() or slot.material_interface==mat:
            mesh.set_material(i,mat)
            u.log('PINE NEEDLE SLOT '+variant+' '+str(i))
    lib.save_loaded_asset(mesh)
u.log('PINE NEEDLES COMPLETE')
