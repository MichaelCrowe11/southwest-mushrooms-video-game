extends Node3D
# Real 3D geometry, perspective camera and lighting. Original character portrait is
# a billboard placeholder until approved rigged fungal models are available.
var hero: Node3D
var camera: Camera3D
var hud: Label
var markers: Array[Node3D] = []
var restored: Array[bool] = [false, false, false]
var locations: Array[Vector3] = [Vector3(-6, 0.4, -4), Vector3(6, 0.4, -8), Vector3(0, 0.4, -14)]
var previous_action := false
var completed := false

func material(color: Color, emissive: bool = false) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	if emissive:
		mat.emission_enabled = true
		mat.emission = color
		mat.emission_energy_multiplier = 1.4
	return mat

func mesh_at(shape: Mesh, p: Vector3, mat: Material, parent: Node3D) -> MeshInstance3D:
	var instance := MeshInstance3D.new()
	instance.mesh = shape
	instance.material_override = mat
	parent.add_child(instance)
	instance.position = p
	return instance

func fungus(p: Vector3, height: float, tint: Color) -> void:
	var stem := CylinderMesh.new()
	stem.top_radius = height * 0.12
	stem.bottom_radius = height * 0.18
	stem.height = height
	mesh_at(stem, p + Vector3.UP * height * 0.5, material(Color(0.56, 0.53, 0.38)), self)
	var cap := SphereMesh.new()
	cap.radius = height * 0.64
	cap.height = height * 0.45
	mesh_at(cap, p + Vector3.UP * height, material(tint), self)

func _ready() -> void:
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color(0.055, 0.12, 0.16)
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.35, 0.65, 0.75)
	env.ambient_light_energy = 0.7
	var atmosphere := WorldEnvironment.new()
	atmosphere.environment = env
	add_child(atmosphere)
	var sun := DirectionalLight3D.new()
	add_child(sun)
	sun.rotation_degrees = Vector3(-52, -30, 0)
	sun.light_color = Color(1, 0.85, 0.58)
	sun.light_energy = 1.3
	sun.shadow_enabled = true
	var ground := PlaneMesh.new()
	ground.size = Vector2(38, 42)
	mesh_at(ground, Vector3(0, 0, -5), material(Color(0.11, 0.24, 0.20)), self)
	var rng := RandomNumberGenerator.new()
	rng.seed = 1927
	for k in range(36):
		var side := -1.0 if k % 2 == 0 else 1.0
		fungus(Vector3(side * rng.randf_range(9.0, 17.0), 0, rng.randf_range(-23.0, 10.0)), rng.randf_range(2.0, 6.0), Color.from_hsv(rng.randf_range(0.42, 0.67), 0.62, 0.8))
	for p in locations:
		var node := Node3D.new()
		add_child(node)
		node.position = p
		var orb := SphereMesh.new()
		orb.radius = 0.6
		orb.height = 1.2
		mesh_at(orb, Vector3.ZERO, material(Color(1, 0.63, 0.15), true), node)
		var light := OmniLight3D.new()
		node.add_child(light)
		light.light_color = Color(1, 0.65, 0.23)
		light.light_energy = 1.6
		light.omni_range = 5.0
		markers.append(node)
	hero = Node3D.new()
	add_child(hero)
	hero.position = Vector3(0, 0.0, 5)
	var sprite := Sprite3D.new()
	sprite.texture = load("res://art/runner-icon.webp")
	sprite.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	sprite.pixel_size = 2.0 / maxf(1.0, float(sprite.texture.get_width()))
	sprite.position.y = 1.1
	hero.add_child(sprite)
	camera = Camera3D.new()
	add_child(camera)
	camera.current = true
	camera.position = hero.position + Vector3(0, 9, 12)
	camera.look_at(hero.position + Vector3(0, 0, -3))
	var layer := CanvasLayer.new()
	add_child(layer)
	hud = Label.new()
	layer.add_child(hud)
	hud.position = Vector2(24, 22)
	hud.add_theme_font_size_override("font_size", 22)
	update_hud()
	if "--smoke" in OS.get_cmdline_user_args():
		for p in locations:
			hero.position = p
			interact()
		if restored.count(true) != 3:
			get_tree().quit(1)
			return
		hero.position = Vector3(0, 0, -19)
		interact()
		print("3D world, original character placeholder, all three relays and exit: ", completed)
		get_tree().quit(0 if completed else 1)

func update_hud() -> void:
	hud.text = "SPORE RUN | 3D PROTOTYPE\nWASD / left stick • E / gamepad A: restore relay\nRelays: %d / 3 • Exit at the far end" % restored.count(true)
	if completed:
		hud.text = "GROVE RESTORED | Prototype complete"

func interact() -> void:
	if completed:
		return
	for i in range(locations.size()):
		if not restored[i] and hero.position.distance_to(locations[i]) < 2.0:
			restored[i] = true
			markers[i].visible = false
	if restored.count(true) == 3 and hero.position.distance_to(Vector3(0, 0, -19)) < 2.5:
		completed = true
	update_hud()

func _physics_process(delta: float) -> void:
	if completed:
		return
	var axis := Vector2.ZERO
	axis.x = float(Input.is_physical_key_pressed(KEY_D)) - float(Input.is_physical_key_pressed(KEY_A))
	axis.y = float(Input.is_physical_key_pressed(KEY_S)) - float(Input.is_physical_key_pressed(KEY_W))
	var pads := Input.get_connected_joypads()
	var action := Input.is_physical_key_pressed(KEY_E)
	if not pads.is_empty():
		var pad := pads[0]
		var stick := Vector2(Input.get_joy_axis(pad, JOY_AXIS_LEFT_X), Input.get_joy_axis(pad, JOY_AXIS_LEFT_Y))
		if stick.length() > 0.18:
			axis = stick
		action = action or Input.is_joy_button_pressed(pad, JOY_BUTTON_A)
	hero.position += Vector3(axis.x, 0, axis.y).limit_length(1) * 5.0 * delta
	hero.position.x = clampf(hero.position.x, -8.0, 8.0)
	hero.position.z = clampf(hero.position.z, -20.0, 7.0)
	camera.position = camera.position.lerp(hero.position + Vector3(0, 9, 12), minf(1.0, delta * 6.0))
	camera.look_at(hero.position + Vector3(0, 0, -3))
	if action and not previous_action:
		interact()
	previous_action = action
