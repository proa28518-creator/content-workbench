extends Node3D
# HD-2D / 2.5D test scene: 3D night alley diorama + 2D pixel-art characters,
# warm lantern lighting, fog, dust motes and a slow camera push.
# Deterministic in time (pure in t) so any frame range can be rendered on a shard.
#   TEST_START  seconds to start from (default 0)
#   TEST_FPS    frames per second (default 30)

const FPS := 30.0
const DURATION := 4.0

var start_t := 0.0
var frame := 0
var cam: Camera3D
var actors := {}
var env_node: WorldEnvironment

# ---------------------------------------------------------------- helpers
func _mat(color: Color, rough := 0.9, emission := Color(0, 0, 0), energy := 0.0) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = color
	m.roughness = rough
	if energy > 0.0:
		m.emission_enabled = true
		m.emission = emission
		m.emission_energy_multiplier = energy
	return m

func _box(size: Vector3, pos: Vector3, mat: Material, shadow := true) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var bm := BoxMesh.new()
	bm.size = size
	mi.mesh = bm
	mi.material_override = mat
	mi.position = pos
	if not shadow:
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(mi)
	return mi

func _quad(size: Vector2, pos: Vector3, mat: Material) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var qm := QuadMesh.new()
	qm.size = size
	mi.mesh = qm
	mi.material_override = mat
	mi.position = pos
	add_child(mi)
	return mi

func _label(text: String, pos: Vector3, color: Color, px := 0.012, fs := 64, outline := 14, rot_y := 0.0) -> Label3D:
	var l := Label3D.new()
	l.text = text
	l.pixel_size = px
	l.font_size = fs
	l.modulate = color
	l.outline_modulate = Color("#0a0c14")
	l.outline_size = outline
	l.shaded = false
	l.no_depth_test = false
	l.position = pos
	l.rotation.y = rot_y
	add_child(l)
	return l

# ---------------------------------------------------------------- textures
func _cobble_tex() -> ImageTexture:
	var n := 64
	var img := Image.create(n, n, false, Image.FORMAT_RGBA8)
	var rng := RandomNumberGenerator.new()
	rng.seed = 4242
	for y in n:
		for x in n:
			var bx := x / 8
			var by := y / 8
			var mortar := (x % 8 == 0) or (y % 8 == 0)
			var c: Color
			if mortar:
				c = Color("#232a3a")
			else:
				var v := 0.42 + 0.14 * rng.randf() + 0.05 * ((bx + by) % 2)
				c = Color(v * 0.82, v * 0.88, v * 1.05)
			img.set_pixel(x, y, c)
	var tex := ImageTexture.create_from_image(img)
	return tex

func _glow_tex() -> ImageTexture:
	var n := 64
	var img := Image.create(n, n, false, Image.FORMAT_RGBA8)
	for y in n:
		for x in n:
			var dx := (x + 0.5) / n * 2.0 - 1.0
			var dy := (y + 0.5) / n * 2.0 - 1.0
			var r := clampf(1.0 - sqrt(dx * dx + dy * dy), 0.0, 1.0)
			var a := pow(r, 2.2)
			img.set_pixel(x, y, Color(1, 0.85, 0.55, a))
	return ImageTexture.create_from_image(img)

# ---------------------------------------------------------------- pixel-art actors
func _rect(img: Image, x: int, y: int, w: int, h: int, c: Color) -> void:
	for yy in range(y, y + h):
		for xx in range(x, x + w):
			if xx >= 0 and yy >= 0 and xx < img.get_width() and yy < img.get_height():
				img.set_pixel(xx, yy, c)

func _make_actor(kind: String, pose: int) -> ImageTexture:
	# 32 x 48 chibi pixel-art sprite
	var img := Image.create(32, 48, false, Image.FORMAT_RGBA8)
	img.fill(Color(0, 0, 0, 0))
	var outline := Color("#141826")
	var skin := Color("#f4d9bd")
	var shadow_skin := Color("#d9b596")
	var white := Color("#f7f4ec")
	var dark := Color("#232a3a")

	var body_col: Color
	var trim: Color
	if kind == "inspector":
		body_col = Color("#27407a")   # police blue
		trim = Color("#f2c94a")       # gold
	else:
		body_col = Color("#e0b84a")   # yellow coat
		trim = Color("#7a4a2a")

	# legs
	_rect(img, 10, 38, 4, 9, dark)
	_rect(img, 18, 38, 4, 9, dark)
	_rect(img, 9, 46, 6, 2, outline)
	_rect(img, 17, 46, 6, 2, outline)

	# torso (16 wide)
	_rect(img, 8, 23, 16, 16, body_col)
	_rect(img, 7, 23, 1, 16, outline)
	_rect(img, 24, 23, 1, 16, outline)
	_rect(img, 8, 38, 16, 1, outline)
	if kind == "inspector":
		# gold buttons + belt + badge
		_rect(img, 13, 26, 2, 2, trim)
		_rect(img, 17, 29, 2, 2, trim)
		_rect(img, 13, 32, 2, 2, trim)
		_rect(img, 8, 34, 16, 2, outline)
		_rect(img, 15, 34, 2, 2, trim)
		_rect(img, 20, 26, 2, 2, trim)  # badge
	else:
		# white shirt triangle + red tie
		_rect(img, 13, 23, 6, 6, white)
		_rect(img, 15, 24, 2, 5, Color("#c8392e"))
		_rect(img, 10, 31, 2, 2, trim)
		_rect(img, 20, 31, 2, 2, trim)

	# arms (resting)
	_rect(img, 5, 25, 3, 11, body_col)
	_rect(img, 4, 25, 1, 11, outline)
	_rect(img, 24, 25, 3, 11, body_col)
	_rect(img, 27, 25, 1, 11, outline)
	_rect(img, 5, 35, 3, 3, skin)
	_rect(img, 24, 35, 3, 3, skin)

	# extra arm pose (pointing up-right / waving)
	if pose == 1:
		if kind == "inspector":
			_rect(img, 5, 22, 3, 9, body_col)
			_rect(img, 4, 22, 1, 9, outline)
		else:
			# boss raises his right arm (screen right) and points up
			_rect(img, 25, 20, 3, 8, body_col)
			_rect(img, 28, 20, 1, 8, outline)
			_rect(img, 26, 13, 3, 8, skin)
			_rect(img, 29, 13, 1, 8, outline)
			_rect(img, 26, 11, 2, 3, skin)

	# head 22 wide, big chibi
	_rect(img, 6, 6, 20, 18, skin)
	_rect(img, 5, 7, 1, 16, outline)
	_rect(img, 26, 7, 1, 16, outline)
	_rect(img, 6, 23, 20, 1, outline)
	_rect(img, 8, 24, 16, 1, outline)
	# ears
	_rect(img, 4, 13, 2, 5, skin)
	_rect(img, 26, 13, 2, 5, skin)
	_rect(img, 3, 14, 1, 3, outline)
	_rect(img, 28, 14, 1, 3, outline)

	# hat
	if kind == "inspector":
		# blue peaked cap
		_rect(img, 5, 2, 22, 5, Color("#1d3262"))
		_rect(img, 4, 3, 1, 4, outline)
		_rect(img, 27, 3, 1, 4, outline)
		_rect(img, 5, 7, 22, 2, Color("#16264c"))
		_rect(img, 26, 8, 4, 2, outline)  # visor
		_rect(img, 12, 4, 8, 2, trim)    # cap badge band
		_rect(img, 14, 3, 4, 4, trim)
		_rect(img, 15, 4, 2, 2, Color("#c8392e"))
	else:
		# dark fedora
		_rect(img, 7, 2, 18, 5, Color("#3a3340"))
		_rect(img, 6, 3, 1, 5, outline)
		_rect(img, 25, 3, 1, 5, outline)
		_rect(img, 4, 7, 24, 2, Color("#2c2632"))
		_rect(img, 3, 7, 1, 2, outline)
		_rect(img, 28, 7, 1, 2, outline)
		_rect(img, 7, 6, 18, 1, Color("#b13b30"))  # hat band

	# face
	if pose == -1:
		# blink / happy closed eyes
		_rect(img, 10, 14, 4, 1, outline)
		_rect(img, 18, 14, 4, 1, outline)
	else:
		# open eyes 3x4
		_rect(img, 10, 12, 3, 4, outline)
		_rect(img, 19, 12, 3, 4, outline)
		_rect(img, 10, 12, 1, 1, white)
		_rect(img, 19, 12, 1, 1, white)
	# eyebrows
	if kind == "inspector":
		_rect(img, 9, 10, 5, 1, Color("#4a5568"))
		_rect(img, 18, 10, 5, 1, Color("#4a5568"))
	else:
		_rect(img, 9, 11, 5, 2, outline)
		_rect(img, 18, 11, 5, 2, outline)
	# cheeks
	_rect(img, 7, 17, 2, 1, Color("#e8a090"))
	_rect(img, 23, 17, 2, 1, Color("#e8a090"))
	# mouth
	if kind == "inspector":
		_rect(img, 14, 18, 4, 1, outline)
	else:
		_rect(img, 13, 18, 6, 2, outline)
		_rect(img, 14, 19, 4, 1, Color("#ff8a8a"))

	return ImageTexture.create_from_image(img)

# ---------------------------------------------------------------- scene build
func _ready() -> void:
	start_t = float(OS.get_environment("TEST_START")) if OS.get_environment("TEST_START") != "" else 0.0

	# ---- environment
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color("#0b1120")
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("#46588a")
	env.ambient_light_energy = 0.55
	env.set("tonemap_mode", 2)  # filmic
	env.set("glow_enabled", true)
	env.set("glow_intensity", 1.1)
	env.set("glow_bloom", 0.25)
	env.set("glow_hdr_threshold", 0.95)
	env.set("glow_blend_mode", 1)
	env.set("fog_enabled", true)
	env.set("fog_light_color", Color("#1d2a4a"))
	env.set("fog_density", 0.018)
	env.set("fog_sky_affect", 0.6)
	env.set("adjustment_enabled", true)
	env.set("adjustment_contrast", 1.08)
	env.set("adjustment_saturation", 1.12)

	env_node = WorldEnvironment.new()
	env_node.environment = env
	add_child(env_node)

	# ---- lights
	var moon := DirectionalLight3D.new()
	moon.rotation_degrees = Vector3(-48, -28, 0)
	moon.light_color = Color("#8aa8ff")
	moon.light_energy = 0.55
	moon.shadow_enabled = true
	add_child(moon)

	# ---- camera
	cam = Camera3D.new()
	cam.fov = 38.0
	cam.near = 0.1
	cam.far = 60.0
	cam.current = true
	add_child(cam)

	# ---- ground: cobblestone alley floor
	var cobble := StandardMaterial3D.new()
	cobble.albedo_texture = _cobble_tex()
	cobble.albedo_color = Color("#b8c4e0")
	cobble.roughness = 0.82
	cobble.uv1_scale = Vector3(9, 16, 1)
	cobble.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST_WITH_MIPMAPS
	var floor_mi := MeshInstance3D.new()
	var pm := PlaneMesh.new()
	pm.size = Vector2(14, 26)
	floor_mi.mesh = pm
	floor_mi.material_override = cobble
	floor_mi.position = Vector3(0, 0, 1)
	add_child(floor_mi)

	# ---- alley side buildings (receding corridor)
	var brick_a := _mat(Color("#3a3550"), 0.95)
	var brick_b := _mat(Color("#4a3a42"), 0.95)
	var brick_c := _mat(Color("#2e3548"), 0.95)
	var side_left := [
		[Vector3(2.4, 6.4, 5.2), Vector3(-3.3, 3.2, 4.8), brick_a],
		[Vector3(2.4, 5.2, 4.6), Vector3(-3.3, 2.6, 0.2), brick_b],
		[Vector3(2.4, 7.0, 4.8), Vector3(-3.3, 3.5, -4.4), brick_c],
	]
	for it in side_left:
		_box(it[0], it[1], it[2])
	var side_right := [
		[Vector3(2.4, 5.4, 5.0), Vector3(3.3, 2.7, 4.8), brick_c],
		[Vector3(2.4, 6.8, 4.8), Vector3(3.3, 3.4, 0.2), brick_a],
		[Vector3(2.4, 5.6, 4.8), Vector3(3.3, 2.8, -4.4), brick_b],
	]
	for it in side_right:
		_box(it[0], it[1], it[2])

	# back wall with a doorway arch
	_box(Vector3(10, 8.6, 0.6), Vector3(0, 4.3, -6.2), brick_c)
	_box(Vector3(2.2, 5.0, 0.2), Vector3(0.2, 2.5, -5.86), _mat(Color("#141826"), 0.9))

	# ---- glowing shop windows on both sides
	var win_mat := _mat(Color("#ffd58a"), 0.4, Color("#ffb347"), 3.2)
	var win_mat2 := _mat(Color("#8fe8ff"), 0.4, Color("#4fc8e8"), 2.4)
	for w in [[Vector3(-2.08, 2.3, 2.6), Vector3(0.06, 1.3, 1.2), win_mat],
			[Vector3(-2.08, 3.6, -2.2), Vector3(0.06, 1.1, 1.0), win_mat2],
			[Vector3(2.08, 2.6, 3.4), Vector3(0.06, 1.4, 1.3), win_mat],
			[Vector3(2.08, 3.9, -1.6), Vector3(0.06, 1.0, 1.1), win_mat2]]:
		_box(w[1], w[0], w[2], false)

	# ---- posters / signs on the back wall
	var poster1 := _mat(Color("#1b263f"), 0.7, Color("#2a3a60"), 0.6)
	_quad(Vector2(1.55, 1.9), Vector3(-1.25, 3.5, -5.82), poster1)
	_label("TATORT", Vector3(-1.25, 3.95, -5.76), Color("#ffd36a"), 0.0125, 64, 16)
	_label("40 FALLE", Vector3(-1.25, 3.35, -5.76), Color("#f2e8cc"), 0.008, 40, 12)

	var poster2 := _mat(Color("#102433"), 0.7, Color("#123a50"), 0.8)
	_quad(Vector2(1.6, 1.95), Vector3(1.25, 3.35, -5.82), poster2)
	_label("UNBEKANNT?", Vector3(1.25, 4.05, -5.76), Color("#8fe8ff"), 0.0085, 42, 12)
	_label("?", Vector3(1.25, 3.15, -5.76), Color("#ffd36a"), 0.03, 64, 20)

	# ---- yellow POLIZEI tape strips across the alley
	var tape_mat := _mat(Color("#f2c94a"), 0.6, Color("#d9a520"), 0.55)
	for seg in [
			[Vector3(4.6, 0.2, 0.04), Vector3(-0.5, 2.35, -1.2), 5.0],
			[Vector3(4.6, 0.18, 0.04), Vector3(0.5, 2.05, -0.9), -4.0],
			[Vector3(4.6, 0.16, 0.04), Vector3(-0.2, 1.75, -1.5), 2.5]]:
		var t := _box(seg[0], seg[1], tape_mat, false)
		t.rotation_degrees.z = seg[2]

	# ---- lanterns: warm emissive spheres + omni lights + glow sprites
	var glow_tex := _glow_tex()
	var lamp_specs := [
		[Vector3(-1.75, 3.7, 1.9), Color("#ffcf7a"), 4.2],
		[Vector3(1.8, 3.35, 0.2), Color("#ffb860"), 3.6],
		[Vector3(0.0, 4.4, -4.6), Color("#ffd58a"), 3.2],
		[Vector3(0.9, 2.7, 4.6), Color("#7fb8ff"), 1.6],
	]
	for ls in lamp_specs:
		var col: Color = ls[1]
		var energy: float = ls[2]
		var sphere := MeshInstance3D.new()
		var sm := SphereMesh.new()
		sm.radius = 0.11
		sm.height = 0.22
		sphere.mesh = sm
		sphere.material_override = _mat(col, 0.3, col, 5.0)
		sphere.position = ls[0]
		add_child(sphere)
		var omni := OmniLight3D.new()
		omni.position = ls[0]
		omni.light_color = col
		omni.light_energy = energy
		omni.omni_range = 9.0
		omni.omni_attenuation = 1.4
		add_child(omni)
		# additive halo sprite
		var gm := StandardMaterial3D.new()
		gm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		gm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		gm.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
		gm.albedo_texture = glow_tex
		gm.albedo_color = Color(col.r, col.g, col.b, 0.75)
		gm.billboard_mode = BaseMaterial3D.BILLBOARD_ENABLED
		gm.billboard_keep_scale = true
		gm.no_depth_test = false
		gm.disable_receive_shadows = true
		var hq := QuadMesh.new()
		hq.size = Vector2(2.4, 2.4)
		hq.material = gm
		var spr := MeshInstance3D.new()
		spr.mesh = hq
		spr.position = ls[0]
		spr.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(spr)

	# ---- the two pixel-art actors
	var a1 := Sprite3D.new()
	a1.texture = _make_actor("inspector", 0)
	a1.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	a1.pixel_size = 0.0325
	a1.position = Vector3(-0.64, 48 * 0.0325 * 0.5, 0.55)
	a1.shaded = true
	add_child(a1)
	actors["inspector"] = a1

	var a2 := Sprite3D.new()
	a2.texture = _make_actor("boss", 0)
	a2.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	a2.pixel_size = 0.0325
	a2.position = Vector3(0.64, 48 * 0.0325 * 0.5, 0.45)
	a2.shaded = true
	add_child(a2)
	actors["boss"] = a2

	# ---- floating dust motes
	var dust := CPUParticles3D.new()
	dust.amount = 70
	dust.lifetime = 6.0
	dust.preprocess = 3.0
	dust.emission_shape = CPUParticles3D.EMISSION_SHAPE_BOX
	dust.emission_box_extents = Vector3(2.2, 2.4, 4.0)
	dust.position = Vector3(0, 2.6, 0.5)
	dust.direction = Vector3(0, 0.3, 0)
	dust.spread = 180.0
	dust.gravity = Vector3(0, 0.04, 0)
	dust.initial_velocity_min = 0.02
	dust.initial_velocity_max = 0.12
	dust.scale_amount_min = 0.5
	dust.scale_amount_max = 1.6
	var qm := QuadMesh.new()
	qm.size = Vector2(0.045, 0.045)
	var dm := StandardMaterial3D.new()
	dm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	dm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	dm.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
	dm.albedo_color = Color(1.0, 0.85, 0.55, 0.75)
	dm.billboard_mode = BaseMaterial3D.BILLBOARD_ENABLED
	dm.billboard_keep_scale = true
	qm.material = dm
	dust.mesh = qm
	add_child(dust)

	_apply_time(0.0)

# ---------------------------------------------------------------- per-frame
func _apply_time(t: float) -> void:
	var u := clampf(t / DURATION, 0.0, 1.0)
	var e := u * u * (3.0 - 2.0 * u)  # smoothstep
	# slow push-in along the alley with a tiny crane move
	var from_pos := Vector3(0.42, 2.65, 8.8)
	var to_pos := Vector3(0.12, 2.35, 7.1)
	var from_tgt := Vector3(0.0, 2.15, -2.0)
	var to_tgt := Vector3(0.03, 2.0, -1.4)
	cam.position = from_pos.lerp(to_pos, e)
	cam.fov = lerpf(38.0, 34.0, e)
	cam.look_at(from_tgt.lerp(to_tgt, e), Vector3.UP)

	# idle bobbing + pose swap (acting)
	var a1: Sprite3D = actors["inspector"]
	var a2: Sprite3D = actors["boss"]
	a1.position.y = 48 * 0.0325 * 0.5 + sin(t * 2.4) * 0.02
	a2.position.y = 48 * 0.0325 * 0.5 + sin(t * 2.4 + 1.2) * 0.025
	a1.rotation.z = sin(t * 1.8) * 0.015
	a2.rotation.z = sin(t * 1.6 + 0.6) * 0.02
	# boss points at the poster, then rests
	var boss_pose := 1 if (t >= 0.9 and t < 2.8) else 0
	if not a2.has_meta("pose") or int(a2.get_meta("pose")) != boss_pose:
		a2.texture = _make_actor("boss", boss_pose)
		a2.set_meta("pose", boss_pose)

func _process(delta: float) -> void:
	var t := start_t + float(frame) / FPS
	_apply_time(t)
	frame += 1
