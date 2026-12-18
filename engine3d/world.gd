extends Node3D
# Native 3D vertical slice. Geometry and characters are provisional, not final art.
const MapView = preload("res://world_map.gd")
const START = Vector3(0, 0.1, 23)
const LANDMARKS = [
	["Dawn Refuge", Vector3(0, 0.1, 23), "Speak to Luna", Color("#e7bd72")],
	["Moonwood", Vector3(-24, 0.1, 1), "Rescue the scout", Color("#87cdcb")],
	["Crystal Basin", Vector3(24, 0.1, 1), "Defeat the guardian", Color("#a59cf6")],
	["The Heart", Vector3(0, 0.1, -26), "Confront the storm", Color("#f5a479")]
]
var hero: CharacterBody3D
var body: Node3D
var camera: Camera3D
var hud: Label
var message: Label
var map: Control
var joystick: Control
var knob: Control
var touch_axis := Vector2.ZERO
var touch_id := -1
var look_id := -1
var yaw := 0.0
var pitch := 0.45
var moving := false
var health := 5
var energy := 3
var xp := 0
var level := 1
var story_started := false
var scout_saved := false
var guardian_defeated := false
var complete := false
var defeated := false
var elapsed := 0.0
var cooldown := 0.0
var dodge_time := 0.0
var invulnerable := 0.0
var direction := Vector3.FORWARD
var notice := "Luna is waiting at Dawn Refuge."
var visited: Array[bool] = [true, false, false, false]
var enemies: Array[Dictionary] = []
var npc: Node3D
var scout: Node3D
var gate: Node3D
var pulse: MeshInstance3D
var beacon: Node3D
var waypoint := -1
var old_input := {}
var rng := RandomNumberGenerator.new()
var audio_player: AudioStreamPlayer
var music_player: AudioStreamPlayer
var sound_enabled := true
var sounds := {}
var map_button: Button

func material(color: Color, glow := false) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = color
	m.roughness = 0.8
	if glow:
		m.emission_enabled = true
		m.emission = color
		m.emission_energy_multiplier = 0.8
	return m

func mesh_at(shape: Mesh, p: Vector3, m: Material, parent: Node3D) -> MeshInstance3D:
	var o := MeshInstance3D.new()
	o.mesh = shape
	o.material_override = m
	parent.add_child(o)
	o.position = p
	return o

func solid_box(p: Vector3, size: Vector3, tint: Color) -> void:
	var b := StaticBody3D.new()
	add_child(b)
	b.position = p
	var m := BoxMesh.new()
	m.size = size
	mesh_at(m, Vector3.ZERO, material(tint), b)
	var c := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = size
	c.shape = shape
	b.add_child(c)

func sphere(p: Vector3, radius: float, tint: Color, parent: Node3D, glow := false) -> MeshInstance3D:
	var m := SphereMesh.new()
	m.radius = radius
	m.height = radius * 2
	m.radial_segments = 16
	m.rings = 8
	return mesh_at(m, p, material(tint, glow), parent)

func fungus(p: Vector3, h: float, tint: Color) -> void:
	var stem := CylinderMesh.new()
	stem.top_radius = h * 0.09
	stem.bottom_radius = h * 0.16
	stem.height = h
	stem.radial_segments = 12
	mesh_at(stem, p + Vector3.UP * h * 0.5, material(Color("#8f9b80")), self)
	var cap := SphereMesh.new()
	cap.radius = h * 0.65
	cap.height = h * 0.38
	cap.radial_segments = 20
	cap.rings = 10
	mesh_at(cap, p + Vector3.UP * h, material(tint), self)
	var gill := TorusMesh.new()
	gill.inner_radius = h * 0.28
	gill.outer_radius = h * 0.58
	gill.rings = 16
	gill.ring_segments = 12
	mesh_at(gill, p + Vector3.UP * (h - 0.2), material(tint.lightened(0.25), true), self)

func creature(tint: Color, scale_factor: float, parent: Node3D) -> Node3D:
	# Deliberately nonhuman fungal silhouette. Original artwork remains the design authority.
	var n := Node3D.new()
	parent.add_child(n)
	n.scale = Vector3.ONE * scale_factor
	var trunk := CapsuleMesh.new()
	trunk.radius = 0.34
	trunk.height = 1.05
	mesh_at(trunk, Vector3(0, 0.66, 0), material(Color("#cebda0")), n)
	var cap := SphereMesh.new()
	cap.radius = 0.82
	cap.height = 0.68
	mesh_at(cap, Vector3(0, 1.34, 0), material(tint), n)
	for x in [-0.19, 0.19]:
		sphere(Vector3(x, 0.97, -0.3), 0.075, Color("#d5fff0"), n, true)
	for x in [-0.27, 0.27]:
		var foot := sphere(Vector3(x, 0.17, -0.04), 0.22, Color("#846f56"), n)
		foot.scale = Vector3(1, 0.7, 1.2)
	return n

func named_actor(p: Vector3, title: String, tint: Color) -> Node3D:
	var n := Node3D.new()
	add_child(n)
	n.position = p
	creature(tint, 1.0, n)
	var label := Label3D.new()
	label.text = title
	label.position = Vector3.UP * 2.25
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.font_size = 44
	label.pixel_size = 0.015
	n.add_child(label)
	return n

func add_enemy(p: Vector3, hp: int, kind: String) -> void:
	var n := Node3D.new()
	add_child(n)
	n.position = p
	var tint := Color("#783b9f") if kind == "shadow" else Color("#d85c69")
	creature(tint, 2.4 if kind == "storm" else (1.65 if kind == "guardian" else 0.85), n)
	var ring := TorusMesh.new()
	ring.inner_radius = 1.25
	ring.outer_radius = 1.46
	var warning := mesh_at(ring, Vector3.UP * 0.06, material(Color("#ff523c"), true), n)
	warning.hide()
	enemies.append({"node":n,"origin":p,"hp":hp,"max":hp,"kind":kind,"wind":0.0,"recover":0.0,"warning":warning})

func _ready() -> void:
	rng.seed = 2801
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color("#132c39")
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("#8bc5ca")
	env.ambient_light_energy = 0.62
	env.fog_enabled = true
	env.fog_light_color = Color("#315064")
	env.fog_density = 0.012
	var we := WorldEnvironment.new()
	we.environment = env
	add_child(we)
	var sun := DirectionalLight3D.new()
	add_child(sun)
	sun.rotation_degrees = Vector3(-48, -32, 0)
	sun.light_color = Color("#ffdda6")
	sun.light_energy = 1.4
	sun.shadow_enabled = true
	solid_box(Vector3(0,-0.5,0),Vector3(76,1,76),Color("#243f38"))
	# Four connected regions and physical rock barriers with gaps.
	for p in [Vector3(-12,1.2,12),Vector3(12,1.2,12),Vector3(-12,1.2,-12),Vector3(12,1.2,-12)]:
		solid_box(p,Vector3(3.5,2.4,11),Color("#394d56"))
	for z in [-37.5,37.5]:
		solid_box(Vector3(0,1,z),Vector3(76,2,1),Color("#304750"))
	for x in [-37.5,37.5]:
		solid_box(Vector3(x,1,0),Vector3(1,2,76),Color("#304750"))
	for k in range(78):
		var p := Vector3(rng.randf_range(-35,35),0,rng.randf_range(-35,35))
		if absf(p.x)<5 or absf(p.z)<4:
			continue
		if LANDMARKS.any(func(l): return p.distance_to(l[1])<6):
			continue
		var tint := Color("#4a8591") if p.x<0 else Color("#8076ad")
		fungus(p,rng.randf_range(1.5,5.3),tint.lightened(rng.randf_range(0,0.16)))
	for l in LANDMARKS:
		var marker := CylinderMesh.new()
		marker.top_radius=3.1
		marker.bottom_radius=3.1
		marker.height=0.07
		mesh_at(marker,l[1]+Vector3(0,-0.04,0),material(l[3]),self)
	npc=named_actor(START+Vector3(0,0,-2.5),"LUNA",Color("#e1b5de"))
	scout=named_actor(LANDMARKS[1][1],"LOST SCOUT",Color("#d7d6a3"))
	add_enemy(Vector3(-22,0.1,3),2,"shadow")
	add_enemy(Vector3(-26,0.1,-2),2,"shadow")
	add_enemy(Vector3(24,0.1,1),5,"guardian")
	add_enemy(Vector3(20,0.1,-3),2,"shadow")
	add_enemy(Vector3(0,0.1,-26),10,"storm")
	enemies[4].node.hide()
	gate=Node3D.new()
	add_child(gate)
	gate.position=LANDMARKS[3][1]
	var arch := TorusMesh.new()
	arch.inner_radius=2.1
	arch.outer_radius=2.5
	var ring := mesh_at(arch,Vector3(0,2.5,0),material(Color("#ae6144"),true),gate)
	ring.rotation_degrees.x=90
	hero=CharacterBody3D.new()
	add_child(hero)
	hero.position=START
	var collision := CollisionShape3D.new()
	var capsule := CapsuleShape3D.new()
	capsule.radius=0.4
	capsule.height=1.5
	collision.shape=capsule
	collision.position.y=0.75
	hero.add_child(collision)
	body=creature(Color("#c78a51"),1.0,hero)
	var pulse_mesh := TorusMesh.new()
	pulse_mesh.inner_radius=2.0
	pulse_mesh.outer_radius=2.18
	pulse=mesh_at(pulse_mesh,Vector3(0,0.1,0),material(Color("#b1fff4"),true),hero)
	pulse.hide()
	beacon=Node3D.new()
	add_child(beacon)
	var b := CylinderMesh.new()
	b.top_radius=0.08
	b.bottom_radius=0.25
	b.height=7
	mesh_at(b,Vector3.UP*3.5,material(Color("#ffe49b"),true),beacon)
	beacon.hide()
	camera=Camera3D.new()
	add_child(camera)
	camera.current=true
	camera.fov=65
	update_camera(1.0)
	create_ui()
	create_audio()
	refresh()
	if "--smoke" in OS.get_cmdline_user_args():
		smoke()

func create_ui() -> void:
	var layer := CanvasLayer.new()
	add_child(layer)
	hud=Label.new()
	layer.add_child(hud)
	hud.position=Vector2(20,16)
	hud.add_theme_font_size_override("font_size",24)
	hud.add_theme_color_override("font_shadow_color",Color.BLACK)
	hud.add_theme_constant_override("shadow_offset_x",2)
	hud.add_theme_constant_override("shadow_offset_y",2)
	message=Label.new()
	layer.add_child(message)
	message.set_anchors_and_offsets_preset(Control.PRESET_CENTER_TOP)
	message.offset_left=-300
	message.offset_right=300
	message.offset_top=15
	message.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER
	message.add_theme_font_size_override("font_size",21)
	map=MapView.new()
	layer.add_child(map)
	map.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	map.world=self
	map.hide()
	var controls := Control.new()
	layer.add_child(controls)
	controls.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	controls.mouse_filter=Control.MOUSE_FILTER_IGNORE
	map_button=ui_button("MAP",controls,Vector2(1,0),Rect2(-124,18,104,54),toggle_map)
	ui_button("SOUND",controls,Vector2(1,0),Rect2(-240,18,104,54),toggle_sound)
	ui_button("ATTACK",controls,Vector2(1,1),Rect2(-146,-116,126,94),strike)
	ui_button("DODGE",controls,Vector2(1,1),Rect2(-250,-86,96,64),dodge)
	ui_button("USE",controls,Vector2(1,1),Rect2(-146,-190,126,64),interact)
	ui_button("JUMP",controls,Vector2(1,1),Rect2(-250,-157,96,64),jump)
	joystick=Panel.new()
	controls.add_child(joystick)
	joystick.set_anchors_and_offsets_preset(Control.PRESET_BOTTOM_LEFT)
	joystick.offset_left=24
	joystick.offset_right=180
	joystick.offset_top=-180
	joystick.offset_bottom=-24
	var style := StyleBoxFlat.new()
	style.bg_color=Color(0.05,0.15,0.2,0.76)
	style.border_color=Color("#b3dfd7")
	style.set_border_width_all(2)
	style.set_corner_radius_all(78)
	joystick.add_theme_stylebox_override("panel",style)
	joystick.mouse_filter=Control.MOUSE_FILTER_IGNORE
	knob=Panel.new()
	joystick.add_child(knob)
	knob.size=Vector2(62,62)
	knob.position=Vector2(47,47)
	knob.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var knob_style := StyleBoxFlat.new()
	knob_style.bg_color=Color("#6ea9a1")
	knob_style.set_corner_radius_all(31)
	knob.add_theme_stylebox_override("panel",knob_style)
	map.move_to_front()

func ui_button(title:String,parent:Control,anchor:Vector2,r:Rect2,callback:Callable) -> Button:
	var b := Button.new()
	b.text=title
	parent.add_child(b)
	b.anchor_left=anchor.x
	b.anchor_right=anchor.x
	b.anchor_top=anchor.y
	b.anchor_bottom=anchor.y
	b.offset_left=r.position.x
	b.offset_top=r.position.y
	b.offset_right=r.end.x
	b.offset_bottom=r.end.y
	b.add_theme_font_size_override("font_size",20)
	b.focus_mode=Control.FOCUS_NONE
	b.button_down.connect(callback)
	return b

func toggle_map() -> void:
	if map.visible:
		map.hide()
	else:
		touch_axis=Vector2.ZERO
		touch_id=-1
		look_id=-1
		knob.position=Vector2(47,47)
		map.show()
		map.queue_redraw()

func select_waypoint(index:int) -> void:
	if index<0 or index>=LANDMARKS.size():
		return
	waypoint=index
	beacon.position=LANDMARKS[index][1]
	beacon.show()
	notice="Waypoint: "+str(LANDMARKS[index][0])
	map.hide()
	refresh()

func _input(event:InputEvent) -> void:
	if not is_instance_valid(map) or map.visible:
		return
	if event is InputEventScreenTouch:
		if event.pressed:
			if joystick.get_global_rect().has_point(event.position):
				touch_id=event.index
				set_stick(event.position)
			elif event.position.x>get_viewport().get_visible_rect().size.x*0.35 and event.position.y<get_viewport().get_visible_rect().size.y-210:
				look_id=event.index
		else:
			if event.index==touch_id:
				touch_id=-1
				touch_axis=Vector2.ZERO
				knob.position=Vector2(47,47)
			if event.index==look_id:
				look_id=-1
	elif event is InputEventScreenDrag:
		if event.index==touch_id:
			set_stick(event.position)
		elif event.index==look_id:
			yaw-=event.relative.x*0.007
			pitch=clampf(pitch+event.relative.y*0.005,0.2,0.9)
	elif event is InputEventMouseMotion and Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT):
		yaw-=event.relative.x*0.007
		pitch=clampf(pitch+event.relative.y*0.005,0.2,0.9)

func set_stick(p:Vector2) -> void:
	touch_axis=((p-joystick.get_global_rect().get_center())/60.0).limit_length(1)
	if touch_axis.length()<0.08:
		touch_axis=Vector2.ZERO
	knob.position=Vector2(47,47)+touch_axis*45

func create_audio() -> void:
	audio_player=AudioStreamPlayer.new()
	add_child(audio_player)
	music_player=AudioStreamPlayer.new()
	add_child(music_player)
	music_player.volume_db=-16
	# Generated original placeholder music and effects. Audio is native Godot playback.
	for pair in [["attack",160.0],["dodge",340.0],["collect",620.0],["hurt",95.0],["jump",280.0]]:
		sounds[pair[0]]=make_wave(pair[1],0.19,false)
	music_player.stream=make_wave(110.0,8.0,true)
	music_player.play()

func make_wave(freq:float,duration:float,loop:bool) -> AudioStreamWAV:
	var rate := 22050
	var count := int(duration*rate)
	var bytes := PackedByteArray()
	bytes.resize(count*2)
	for i in range(count):
		var t := float(i)/rate
		var v := sin(TAU*freq*t)*0.45
		if loop:
			var note: int = [0,7,12,3,5,10,7,3][int(t/0.5)%8]
			v=sin(TAU*freq*t)*0.22+sin(TAU*freq*2.0*pow(2.0,float(note)/12.0)*t)*0.18
			v*=minf(1.0,minf(t/0.03,(duration-t)/0.03))
		else:
			v*=maxf(0.0,1.0-t/duration)
		bytes.encode_s16(i*2,int(clampf(v,-1,1)*30000))
	var wav := AudioStreamWAV.new()
	wav.format=AudioStreamWAV.FORMAT_16_BITS
	wav.mix_rate=rate
	wav.data=bytes
	if loop:
		wav.loop_mode=AudioStreamWAV.LOOP_FORWARD
		wav.loop_end=count
	return wav

func sound(name:String) -> void:
	if sound_enabled and sounds.has(name):
		audio_player.stream=sounds[name]
		audio_player.play()

func toggle_sound() -> void:
	sound_enabled=not sound_enabled
	music_player.stream_paused=not sound_enabled
	if not sound_enabled:
		audio_player.stop()

func active(e:Dictionary) -> bool:
	return e.hp>0 and (e.kind!="storm" or (scout_saved and guardian_defeated))

func strike() -> void:
	if map.visible or complete or defeated or cooldown>0:
		return
	cooldown=0.42
	pulse.show()
	sound("attack")
	for e in enemies:
		if active(e) and hero.position.distance_to(e.node.position)<(4.2 if e.kind=="storm" else 3.1):
			e.hp=maxi(0,e.hp-(2 if level>=2 else 1))
			e.wind=0.0
			e.warning.hide()
			e.recover=0.5
			if e.hp==0:
				e.node.hide()
				xp+=100 if e.kind=="shadow" else 250
				if e.kind=="guardian":
					guardian_defeated=true
					notice="Guardian defeated. Its power is yours."
				if e.kind=="storm":
					complete=true
					notice="The storm is broken. The world lives again."
				if xp>=300 and level==1:
					level=2
					health=5
					energy=3
					notice="Level 2 — stronger Spore Pulse and restored health!"
					sound("collect")
	refresh()

func interact() -> void:
	if map.visible or complete:
		return
	if defeated:
		restart()
		return
	if hero.position.distance_to(npc.position)<3.5:
		story_started=true
		health=5
		energy=3
		notice="Luna: Find our scout in Moonwood. Break the Crystal Guardian."
	elif not scout_saved and hero.position.distance_to(scout.position)<3.5:
		if not story_started:
			notice="Speak to Luna at Dawn Refuge first."
		elif enemies[0].hp+enemies[1].hp>0:
			notice="Defeat the shadows before freeing the scout."
		else:
			scout_saved=true
			scout.hide()
			xp+=100
			notice="Scout: The Heart is sealed. The guardian holds its power."
			sound("collect")
	elif hero.position.distance_to(gate.position)<5:
		notice="The Heart opens. Defeat the storm." if scout_saved and guardian_defeated else "The Heart is sealed. Rescue the scout and defeat the guardian."
	else:
		notice="Explore, fight, and approach a character to interact."
	refresh()

func dodge() -> void:
	if map.visible or defeated or complete or energy<=0 or dodge_time>0:
		return
	energy-=1
	dodge_time=0.22
	invulnerable=0.5
	sound("dodge")
	refresh()

func jump() -> void:
	if not map.visible and not defeated and hero.is_on_floor():
		hero.velocity.y=6.1
		sound("jump")

func restart() -> void:
	health=5
	energy=3
	defeated=false
	hero.position=START
	hero.velocity=Vector3.ZERO
	invulnerable=1.0
	notice="Luna: Take your time. The world is waiting."
	refresh()

func refresh() -> void:
	if not is_instance_valid(hud):
		return
	hud.text="SPORE RUN  |  LEVEL %d\nHealth %d/5   Dodge %d/3   XP %d\nScout %s   Guardian %s" % [level,health,energy,xp,"✓" if scout_saved else "—","✓" if guardian_defeated else "—"]
	message.text=notice
	if scout_saved and guardian_defeated and enemies[4].hp>0:
		enemies[4].node.show()
	if defeated:
		message.text="Defeated. Press USE / E to return to Dawn Refuge."
	if map.visible:
		map.queue_redraw()

func update_camera(delta:float) -> void:
	var offset:=Vector3(sin(yaw)*cos(pitch),sin(pitch),cos(yaw)*cos(pitch))*9.0
	var target:=hero.position+Vector3.UP*1.1
	camera.position=camera.position.lerp(target+offset,minf(1,delta*9))
	camera.look_at(target)

func edge(name:String,value:bool) -> bool:
	var result:=value and not bool(old_input.get(name,false))
	old_input[name]=value
	return result

func _physics_process(delta:float) -> void:
	if edge("map",Input.is_physical_key_pressed(KEY_M)):
		toggle_map()
	if map.visible:
		return
	if edge("use",Input.is_physical_key_pressed(KEY_E)):
		interact()
	if complete or defeated:
		return
	elapsed+=delta
	cooldown=maxf(0,cooldown-delta)
	invulnerable=maxf(0,invulnerable-delta)
	dodge_time=maxf(0,dodge_time-delta)
	pulse.visible=cooldown>0.22
	var axis:=touch_axis+Vector2(float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)),float(Input.is_physical_key_pressed(KEY_S))-float(Input.is_physical_key_pressed(KEY_W)))
	var pads:=Input.get_connected_joypads()
	var attack:=Input.is_physical_key_pressed(KEY_SPACE)
	var evade:=Input.is_physical_key_pressed(KEY_SHIFT)
	var leap:=Input.is_physical_key_pressed(KEY_J)
	if not pads.is_empty():
		var pad:=pads[0]
		var stick:=Vector2(Input.get_joy_axis(pad,JOY_AXIS_LEFT_X),Input.get_joy_axis(pad,JOY_AXIS_LEFT_Y))
		if stick.length()>0.18:
			axis=stick
		yaw-=Input.get_joy_axis(pad,JOY_AXIS_RIGHT_X)*delta*2
		attack=attack or Input.is_joy_button_pressed(pad,JOY_BUTTON_X)
		evade=evade or Input.is_joy_button_pressed(pad,JOY_BUTTON_B)
		leap=leap or Input.is_joy_button_pressed(pad,JOY_BUTTON_Y)
		if edge("paduse",Input.is_joy_button_pressed(pad,JOY_BUTTON_A)):
			interact()
	if edge("attack",attack):
		strike()
	if edge("dodge",evade):
		dodge()
	if edge("jump",leap):
		jump()
	axis=axis.limit_length(1)
	var movement:=Vector3(axis.x,0,axis.y).rotated(Vector3.UP,yaw)
	if movement.length()>0.08:
		direction=movement.normalized()
		body.rotation.y=atan2(-direction.x,-direction.z)
	var speed:=8.0 if dodge_time>0 else 5.5
	if dodge_time>0:
		movement=direction*2
	hero.velocity.x=movement.x*speed
	hero.velocity.z=movement.z*speed
	hero.velocity.y-=18.0*delta
	hero.move_and_slide()
	body.position.y=absf(sin(elapsed*13))*0.075 if axis.length()>0.08 else 0.0
	update_camera(delta)
	if energy<3 and int(elapsed/4)!=int((elapsed-delta)/4):
		energy+=1
		refresh()
	for i in range(LANDMARKS.size()):
		if hero.position.distance_to(LANDMARKS[i][1])<8 and not visited[i]:
			visited[i]=true
			notice="Discovered: "+str(LANDMARKS[i][0])
			refresh()
	for e in enemies:
		if not active(e):
			continue
		var n:Node3D=e.node
		var d:=n.position.distance_to(hero.position)
		e.recover=maxf(0,e.recover-delta)
		if e.wind>0:
			e.wind-=delta
			if e.wind<=0:
				e.warning.hide()
				if d<(3.2 if e.kind=="storm" else 1.9) and invulnerable<=0:
					health-=1
					invulnerable=1.2
					sound("hurt")
					defeated=health<=0
					refresh()
				e.recover=0.8
			continue
		if d<2.4 and e.recover<=0:
			e.wind=0.36 if e.kind=="storm" and e.hp<=5 else 0.7
			e.warning.show()
		elif d<10 and d>1.4:
			var target:=Vector3(hero.position.x,n.position.y,hero.position.z)
			n.position=n.position.move_toward(target,delta*(3.0 if e.kind=="storm" else 2.0))
		elif d>=10:
			n.position=n.position.move_toward(e.origin,delta)

func smoke() -> void:
	# Exercise real state transitions with deterministic positions, not a recorded movie.
	select_waypoint(1)
	var ok:=waypoint==1 and beacon.visible
	hero.position=npc.position
	interact()
	ok=ok and story_started
	hero.position=scout.position
	interact()
	ok=ok and not scout_saved
	for i in [0,1,2]:
		hero.position=enemies[i].node.position
		while enemies[i].hp>0:
			cooldown=0
			strike()
	hero.position=scout.position
	interact()
	ok=ok and scout_saved and guardian_defeated and level>=2
	var earned:=xp
	interact()
	ok=ok and xp==earned
	set_stick(joystick.get_global_rect().get_center()+Vector2(50,0))
	look_id=7
	toggle_map()
	ok=ok and map.visible and touch_axis==Vector2.ZERO and look_id==-1 and knob.position==Vector2(47,47)
	select_waypoint(3)
	ok=ok and not map.visible and waypoint==3
	hero.position=enemies[4].node.position
	while enemies[4].hp>0:
		cooldown=0
		strike()
	ok=ok and complete
	print("native 3D map waypoint, quest gates, combat, progression, final boss: ",ok)
	# Flush queued voices before the headless runner tears down the audio server.
	set_physics_process(false)
	audio_player.stop()
	music_player.stop()
	audio_player.stream=null
	music_player.stream=null
	sounds.clear()
	await get_tree().create_timer(0.35).timeout
	get_tree().quit(0 if ok else 1)

