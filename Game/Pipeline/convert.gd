extends SceneTree
var g
var f
func _initialize():
	call_deferred("run")
func run():
	g=load("res://main.tscn").instantiate()
	root.add_child(g)
	await process_frame
	for i in 4:
		g.launch(i,false)
		await physics_frame
		open_file("Map"+str(i))
		walk(g.world,Transform3D.IDENTITY,0)
		close_file()
	for i in 6:
		g.state.item=i
		g.equip()
		open_file("Hand"+str(i))
		walk(g.gun,g.gun.global_transform.affine_inverse(),0)
		close_file()
	for i in 5:
		g.spawn(Vector3.ZERO,{kind=i,hp=90})
		var b=g.mobs.keys().back()
		open_file("Dead"+str(i))
		walk(b,b.global_transform.affine_inverse(),0,b.get_meta("rig"))
		close_file()
		g.mobs.erase(b)
		b.free()
	quit()
func open_file(name):
	print("Collecting ",name)
	f=FileAccess.open("D:/StayLitUE/Content/Ward/"+name+".bin",FileAccess.WRITE)
func close_file():
	f.store_32(0)
	f.close()
func vec(v):
	f.store_float(-100*v.z)
	f.store_float(100*v.x)
	f.store_float(100*v.y)
func rgb(c):
	f.store_8(roundi(clamp(c.r,0.,1.)*255))
	f.store_8(roundi(clamp(c.g,0.,1.)*255))
	f.store_8(roundi(clamp(c.b,0.,1.)*255))
	f.store_8(255)
func walk(n,base,bone,rig=[]):
	if n in rig:
		bone=rig.find(n)+1
		f.store_32(5)
		f.store_32(bone)
		vec(base*n.global_position)
	if n is MeshInstance3D and n.is_visible_in_tree() and n.mesh:
		collect(n.mesh,base*n.global_transform,n.material_override,bone)
	elif n is MultiMeshInstance3D:
		var mm=n.multimesh
		for j in mm.instance_count:
			if j%2==0:collect(mm.mesh,base*n.global_transform*mm.get_instance_transform(j),null,bone)
	elif n is CollisionShape3D and n.get_parent() is StaticBody3D:
		f.store_32(2)
		vec(n.global_position)
		if n.shape is BoxShape3D:vec(n.shape.size)
		else:vec(Vector3(n.shape.radius*1.5,n.shape.height,n.shape.radius*1.5))
		f.store_float(-n.global_rotation.y*180/PI)
		var b=n.get_parent()
		f.store_32(1 if b.has_meta("gen") else (2 if b.has_meta("bench") else (3 if b.has_meta("rx") else 0)))
	elif n is OmniLight3D:
		f.store_32(3)
		vec(n.global_position)
		rgb(n.light_color)
		f.store_float(n.omni_range*100.)
		f.store_float(n.light_energy)
	elif n is Label3D:
		f.store_32(4)
		vec(n.global_position)
		rgb(n.modulate)
		f.store_float(n.pixel_size*6400.)
		var txt=n.text.to_utf8_buffer()
		f.store_32(txt.size())
		f.store_buffer(txt)
	for child in n.get_children():walk(child,base,bone,rig)
func collect(mesh,tr,override,bone):
	for idx in mesh.get_surface_count():
		var m=override if override else mesh.surface_get_material(idx)
		var layer=0
		var col=Color("444b39")
		var zone=-1
		var kind=-1
		if m is StandardMaterial3D:
			col=m.albedo_color
			if m.emission_enabled:
				col=m.emission
				layer=2
		elif m is ShaderMaterial:
			if m.shader.resource_path.ends_with("finish.gdshader"):col=m.get_shader_parameter("base")
			elif m.shader.resource_path.ends_with("surface.gdshader"):
				kind=m.get_shader_parameter("kind")
				col=m.get_shader_parameter("tint")
				if kind in [12,15,30,31,32]:
					layer=1 if kind==30 else (6 if kind==15 else 4)
					col=Color.WHITE if kind!=30 else Color("7198b3")
			elif m.shader.resource_path.ends_with("flesh.gdshader"):
				zone=m.get_shader_parameter("zone")
				layer=3 if zone<4 else 0
				col=Color.WHITE if zone<2 else (m.get_shader_parameter("shade").lightened(.25) if zone<4 else Color("926358"))
			else:col=Color("283728")
		var arr=mesh.surface_get_arrays(idx)
		var vertices=arr[Mesh.ARRAY_VERTEX]
		var normals=arr[Mesh.ARRAY_NORMAL]
		var uvs=arr[Mesh.ARRAY_TEX_UV]
		var indices=arr[Mesh.ARRAY_INDEX]
		f.store_32(1)
		f.store_32(layer)
		f.store_32(bone)
		rgb(col)
		f.store_32(vertices.size())
		var normal_basis=tr.basis.inverse().transposed()
		var middle=tr.origin
		for j in vertices.size():
			var v=tr*vertices[j]
			var nor=(normal_basis*normals[j]).normalized() if normals!=null else Vector3.UP
			vec(v)
			vec(nor*.01)
			var uv=uvs[j] if uvs!=null else Vector2.ZERO
			if layer==3:
				uv=(uv.clamp(Vector2.ONE*.011,Vector2.ONE*.989)+Vector2(zone%2,int(zone/2)))*.5
			if layer in [1,4,6]:
				var q=v-middle
				var a=nor.abs()
				var dim=Vector2(q.x,q.z) if a.y>.58 else Vector2(q.x if a.z>.58 else q.z,-q.y)
				var step=4. if kind in [30,31,32] else 1.
				uv=((dim/step+Vector2.ONE*.5).clamp(Vector2.ZERO,Vector2.ONE)*.98+Vector2.ONE*.01+Vector2(1 if kind in [12,15] else 0,1 if kind in [15,30,31] else 0))*.5
			f.store_float(uv.x)
			f.store_float(uv.y)
		if indices==null or !indices.size():
			f.store_32(vertices.size())
			for j in vertices.size():f.store_32(j)
		else:
			f.store_32(indices.size())
			f.store_buffer(indices.to_byte_array())

