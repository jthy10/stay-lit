import unreal as u, os
root=os.path.dirname(os.path.abspath(__file__))
for n in ('Face','Body'):
 p='/MetaHumanCharacter/'+('Face/' if n=='Face' else 'Body/IdentityTemplate/')+'SKM_'+n
 mesh=u.load_asset(p)
 u.log_warning('EXPORTING '+str(mesh))
 if not mesh:continue
 t=u.AssetExportTask()
 t.object=mesh
 t.filename=os.path.join(root,n+'.fbx')
 t.automated=True
 t.prompt=False
 t.replace_identical=True
 t.exporter=u.SkeletalMeshExporterFBX()
 opts=u.FbxExportOption()
 opts.set_editor_property('level_of_detail',False)
 opts.set_editor_property('export_morph_targets',False)
 t.options=opts
 u.log_warning('EXPORTED '+str(u.Exporter.run_asset_export_task(t)))
