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
var hero_sprite: Sprite3D
var exit_gate: Node3D
var enemies: Array[Node3D] = []
var enemy_origins: Array[Vector3] = []
var enemy_health: Array[int] = []
var health := 3
var invulnerable := 0.0
var strike_cooldown := 0.0
var previous_strike := false
var elapsed := 0.0
var notice := "Restore the relays and escape the grove."
var fallen := false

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
	hero_sprite = sprite
	sprite.texture = load("res://art/runner-icon.webp")
	sprite.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	sprite.pixel_size = 2.0 / maxf(1.0, float(sprite.texture.get_width()))
	sprite.position.y = 1.1
	hero.add_child(sprite)
	create_encounters()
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
		hero.position = Vector3(0, 0, -19)
		interact()
		if completed:
			get_tree().quit(1)
			return
		hero.position = enemies[0].position
		strike()
		strike_cooldown = 0.0
		strike()
		if enemy_health[0] != 0:
			get_tree().quit(1)
			return
		for p in locations:
			hero.position = p
			interact()
		hero.position = Vector3(0, 0, -19)
		interact()
		print("combat, locked exit, all three relays and exit: ", completed)
		get_tree().quit(0 if completed else 1)

func create_encounters() -> void:
	exit_gate = Node3D.new()
	add_child(exit_gate)
	exit_gate.position = Vector3(0, 0, -19)
	var arch := TorusMesh.new()
	arch.inner_radius = 1.2
	arch.outer_radius = 1.6
	var arch_mesh := mesh_at(arch, Vector3(0, 1.6, 0), material(Color(0.12, 0.72, 0.86), true), exit_gate)
	arch_mesh.rotation_degrees.x = 90.0
	for point in [Vector3(-3, 0, -1), Vector3(3, 0, -11), Vector3(-4, 0, -16)]:
		var enemy := Node3D.new()
		add_child(enemy)
		enemy.position = point
		var shape := SphereMesh.new()
		shape.radius = 0.52
		shape.height = 1.04
		mesh_at(shape, Vector3.UP * 0.65, material(Color(0.76, 0.13, 0.72), true), enemy)
		enemies.append(enemy)
		enemy_origins.append(point)
		enemy_health.append(2)

func strike() -> void:
	if strike_cooldown > 0.0 or fallen or completed:
		return
	strike_cooldown = 0.45
	var hit := false
	for i in range(enemies.size()):
		if enemy_health[i] > 0 and hero.position.distance_to(enemies[i].position) < 2.2:
			enemy_health[i] -= 1
			hit = true
			if enemy_health[i] == 0:
				enemies[i].visible = false
	notice = "Spore pulse hit!" if hit else "Move closer to a shadow to attack."
	update_hud()

func reset_level() -> void:
	hero.position = Vector3(0, 0, 5)
	health = 3
	fallen = false
	invulnerable = 1.0
	strike_cooldown = 0.0
	for i in range(restored.size()):
		restored[i] = false
		markers[i].visible = true
	for i in range(enemies.size()):
		enemy_health[i] = 2
		enemies[i].visible = true
		enemies[i].position = enemy_origins[i]
	notice = "Try again. Avoid shadows and use Spore Pulse."
	update_hud()

func update_hud() -> void:
	hud.text = "SPORE RUN | 3D PROTOTYPE\nWASD / left stick • E / A: interact • Space / X: pulse\nHealth: %d/3 | Relays: %d/3 | Shadows: %d/3\n%s" % [health, restored.count(true), enemy_health.count(0), notice]
	if fallen:
		hud.text = "The grove has fallen. Press R or gamepad A to retry."
	if completed:
		hud.text = "GROVE RESTORED | Prototype complete"

func interact() -> void:
	if completed:
		return
	for i in range(locations.size()):
		if not restored[i] and hero.position.distance_to(locations[i]) < 2.0:
			restored[i] = true
			markers[i].visible = false
			notice = "Relay restored. Find the next golden light."
	if hero.position.distance_to(Vector3(0, 0, -19)) < 2.5:
		if restored.count(true) == 3:
			completed = true
		else:
			notice = "Exit sealed until all three relays are restored."
	update_hud()

func _physics_process(delta: float) -> void:
	if completed:
		return
	elapsed += delta
	invulnerable = maxf(0.0, invulnerable - delta)
	strike_cooldown = maxf(0.0, strike_cooldown - delta)
	var axis := Vector2.ZERO
	axis.x = float(Input.is_physical_key_pressed(KEY_D)) - float(Input.is_physical_key_pressed(KEY_A))
	axis.y = float(Input.is_physical_key_pressed(KEY_S)) - float(Input.is_physical_key_pressed(KEY_W))
	var pads := Input.get_connected_joypads()
	var action := Input.is_physical_key_pressed(KEY_E)
	var attack := Input.is_physical_key_pressed(KEY_SPACE)
	var retry := Input.is_physical_key_pressed(KEY_R)
	if not pads.is_empty():
		var pad := pads[0]
		var stick := Vector2(Input.get_joy_axis(pad, JOY_AXIS_LEFT_X), Input.get_joy_axis(pad, JOY_AXIS_LEFT_Y))
		if stick.length() > 0.18:
			axis = stick
		action = action or Input.is_joy_button_pressed(pad, JOY_BUTTON_A)
		attack = attack or Input.is_joy_button_pressed(pad, JOY_BUTTON_X)
	if fallen:
		if retry or (action and not previous_action):
			reset_level()
		previous_action = action
		return
	hero.position += Vector3(axis.x, 0, axis.y).limit_length(1) * 5.0 * delta
	hero.position.x = clampf(hero.position.x, -8.0, 8.0)
	hero.position.z = clampf(hero.position.z, -20.0, 7.0)
	camera.position = camera.position.lerp(hero.position + Vector3(0, 9, 12), minf(1.0, delta * 6.0))
	camera.look_at(hero.position + Vector3(0, 0, -3))
	if action and not previous_action:
		interact()
	previous_action = action
	if attack and not previous_strike:
		strike()
	previous_strike = attack
	for i in range(enemies.size()):
		if enemy_health[i] == 0:
			continue
		var enemy := enemies[i]
		var distance := enemy.position.distance_to(hero.position)
		if distance < 5.0 and distance > 0.8:
			enemy.position = enemy.position.move_toward(hero.position, delta * 1.45)
		elif distance >= 5.0:
			var p := enemy_origins[i] + Vector3(sin(elapsed + float(i)) * 1.4, 0, cos(elapsed + float(i)) * 0.8)
			enemy.position = enemy.position.move_toward(p, delta)
		if distance < 1.0 and invulnerable <= 0.0:
			health -= 1
			invulnerable = 1.6
			notice = "A shadow hit you!"
			fallen = health <= 0
			update_hud()
	hero_sprite.modulate.a = 0.48 if invulnerable > 0.0 and int(elapsed * 12.0) % 2 == 0 else 1.0
