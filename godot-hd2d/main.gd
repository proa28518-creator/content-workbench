extends Node3D
# HD-2D test plate: a rain-soaked night alley in Godot 4.8 (3D environment only).
# The Inspector and the Boss are rendered on a separate transparent layer by the cartoon engine
# with the SAME camera keys (res://camera.json, camera_moves.path() Hermite spline replicated here).
# World units: 1 = the engine's head diameter D, ground y = 0, +Y up. Characters stand ~3.5 D tall.
# Deterministic in t (pure function of frame index) so the render can be sharded / repeated.
#   TEST_START  seconds to start from (default 0)
#   TEST_FPS    frames per second (default 30)

const FPS := 30.0

# ---------------------------------------------------------------- state
var start_t := 0.0
var frame := 0
var cam: Camera3D
var cam_keys: Array = []
var glow_tex: ImageTexture
var ring_tex: ImageTexture
var ui_font: Font = null
var rain_nodes: Array = []
var rain_meta: Array = []
var dust_nodes: Array = []
var dust_meta: Array = []
var ripple_nodes: Array = []
var ripple_mats: Array = []
var ripple_meta: Array = []
var floor_y := 0.0105

# ---------------------------------------------------------------- materials / mesh helpers
func _mat(color: Color, rough := 0.9, emission := Color(0, 0, 0), energy := 0.0, metallic := 0.0, spec := 0.5) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = color
	m.roughness = rough
	m.metallic = metallic
	m.metallic_specular = spec
	if energy > 0.0:
		m.emission_enabled = true
		m.emission = emission
		m.emission_energy_multiplier = energy
	return m

func _add_mat(tex: Texture2D, col: Color, billboard := false, ndt := false) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	m.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
	m.albedo_texture = tex
	m.albedo_color = col
	m.disable_receive_shadows = true
	m.no_depth_test = ndt
	if billboard:
		m.billboard_mode = BaseMaterial3D.BILLBOARD_ENABLED
		m.billboard_keep_scale = true
	return m

func _box_p(parent: Node, size: Vector3, pos: Vector3, mat: Material, shadow := true, rot := Vector3.ZERO) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var bm := BoxMesh.new()
	bm.size = size
	mi.mesh = bm
	mi.material_override = mat
	mi.position = pos
	mi.rotation = rot
	if not shadow:
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(mi)
	return mi

func _box(size: Vector3, pos: Vector3, mat: Material, shadow := true, rot := Vector3.ZERO) -> MeshInstance3D:
	return _box_p(self, size, pos, mat, shadow, rot)

func _cyl_p(parent: Node, r_top: float, r_bot: float, h: float, pos: Vector3, mat: Material, rot := Vector3.ZERO, shadow := true, segs := 18) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var cm := CylinderMesh.new()
	cm.top_radius = r_top
	cm.bottom_radius = r_bot
	cm.height = h
	cm.radial_segments = segs
	cm.rings = 1
	mi.mesh = cm
	mi.material_override = mat
	mi.position = pos
	mi.rotation = rot
	if not shadow:
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(mi)
	return mi

func _sphere_p(parent: Node, r: float, pos: Vector3, mat: Material, scl := Vector3.ONE, shadow := true) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var sm := SphereMesh.new()
	sm.radius = r
	sm.height = r * 2.0
	sm.radial_segments = 20
	sm.rings = 10
	mi.mesh = sm
	mi.material_override = mat
	mi.position = pos
	mi.scale = scl
	if not shadow:
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(mi)
	return mi

func _segment(a: Vector3, b: Vector3, r: float, mat: Material, shadow := false) -> MeshInstance3D:
	var d := b - a
	var L := d.length()
	var mi := MeshInstance3D.new()
	var cm := CylinderMesh.new()
	cm.top_radius = r
	cm.bottom_radius = r
	cm.height = L
	cm.radial_segments = 8
	cm.rings = 1
	mi.mesh = cm
	mi.material_override = mat
	mi.position = (a + b) * 0.5
	var yv := d.normalized()
	var ref := Vector3(0, 0, 1)
	if absf(yv.z) > 0.9:
		ref = Vector3(1, 0, 0)
	var xv := yv.cross(ref).normalized()
	var zv := xv.cross(yv).normalized()
	mi.basis = Basis(xv, yv, zv)
	if not shadow:
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(mi)
	return mi

func _halo(pos: Vector3, size: Vector2, col: Color, billboard := true, ndt := true) -> MeshInstance3D:
	var m := _add_mat(glow_tex, col, billboard, ndt)
	var q := QuadMesh.new()
	q.size = size
	q.material = m
	var mi := MeshInstance3D.new()
	mi.mesh = q
	mi.position = pos
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(mi)
	return mi

func _floor_glow(pos: Vector3, size: Vector2, col: Color) -> void:
	floor_y += 0.0006
	var m := _add_mat(glow_tex, col, false, false)
	var q := QuadMesh.new()
	q.size = size
	q.material = m
	var mi := MeshInstance3D.new()
	mi.mesh = q
	mi.position = Vector3(pos.x, floor_y, pos.z)
	mi.rotation.x = -PI * 0.5
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(mi)

func _label_node(text: String, pos: Vector3, col: Color, fs: int, px: float, outline := 0, out_col := Color("#0a0c14")) -> Label3D:
	var l := Label3D.new()
	l.text = text
	l.font_size = fs
	l.pixel_size = px
	l.modulate = col
	l.outline_size = outline
	l.outline_modulate = out_col
	l.shaded = false
	l.double_sided = false
	l.position = pos
	l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	l.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	if ui_font != null:
		l.font = ui_font
	return l

func _label(text: String, pos: Vector3, col: Color, fs: int, px: float, outline := 0, out_col := Color("#0a0c14"), rot_y := 0.0) -> Label3D:
	var l := _label_node(text, pos, col, fs, px, outline, out_col)
	l.rotation.y = rot_y
	add_child(l)
	return l

# ---------------------------------------------------------------- textures
func _glow_tex() -> ImageTexture:
	var n := 96
	var img := Image.create(n, n, false, Image.FORMAT_RGBA8)
	for y in n:
		for x in n:
			var u := (float(x) + 0.5) / n * 2.0 - 1.0
			var v := (float(y) + 0.5) / n * 2.0 - 1.0
			var r := clampf(1.0 - sqrt(u * u + v * v), 0.0, 1.0)
			var a := clampf(pow(r, 2.2) * 0.72 + pow(r, 7.0) * 0.55, 0.0, 1.0)
			img.set_pixel(x, y, Color(1, 1, 1, a))
	return ImageTexture.create_from_image(img)

func _ring_tex() -> ImageTexture:
	var n := 48
	var img := Image.create(n, n, false, Image.FORMAT_RGBA8)
	for y in n:
		for x in n:
			var u := (float(x) + 0.5) / n * 2.0 - 1.0
			var v := (float(y) + 0.5) / n * 2.0 - 1.0
			var d := sqrt(u * u + v * v)
			var a := clampf(1.0 - absf(d - 0.70) / 0.13, 0.0, 1.0)
			img.set_pixel(x, y, Color(1, 1, 1, a * a))
	return ImageTexture.create_from_image(img)

func _cobble_tex() -> ImageTexture:
	var n := 256
	var img := Image.create(n, n, false, Image.FORMAT_RGBA8)
	img.fill(Color(0.032, 0.042, 0.078))
	var rng := RandomNumberGenerator.new()
	rng.seed = 9917
	var row_h := 16
	var rows := n / row_h
	for r in rows:
		var x := -rng.randi_range(0, 14)
		while x < n:
			var sw := rng.randi_range(16, 27)
			var tone := rng.randf()
			var hue := rng.randf()
			for yy in range(2, row_h - 2):
				for xx in range(2, sw - 2):
					var px := posmod(x + xx, n)
					var v := 0.55 + 0.55 * tone + 0.10 * rng.randf()
					var c := Color(0.17 + 0.13 * v, 0.21 + 0.16 * v, 0.33 + 0.25 * v)
					if hue > 0.82:
						c = c.lerp(Color(0.46, 0.33, 0.44), 0.36)
					elif hue < 0.15:
						c = c.lerp(Color(0.20, 0.38, 0.48), 0.32)
					if xx <= 3 or yy <= 3:
						c = c.lightened(0.16)
					elif xx >= sw - 4 or yy >= row_h - 4:
						c = c.darkened(0.24)
					if rng.randf() > 0.935:
						c = c.lightened(0.24)
					img.set_pixel(px, r * row_h + yy, c)
			x += sw + 3
	img.generate_mipmaps()
	return ImageTexture.create_from_image(img)

func _load_font() -> void:
	for p in ["res://DejaVuSans-Bold.ttf", "res://fonts/DejaVuSans-Bold.ttf"]:
		if FileAccess.file_exists(p):
			var f := FontFile.new()
			var err := f.load_dynamic_font(p)
			if err == OK:
				ui_font = f
				print("HD2D: loaded font ", p)
				return
	print("HD2D: using built-in label font")

# ---------------------------------------------------------------- scene pieces
func _wall_window(face_x: float, dir: int, z: float, y: float, w: float, h: float, col: Color, energy: float, frame_col: Color, halo := 0.0, sill := true) -> void:
	_box(Vector3(0.07, h + 0.20, w + 0.20), Vector3(face_x + dir * 0.035, y, z), _mat(frame_col, 0.82), false)
	_box(Vector3(0.05, h, w), Vector3(face_x + dir * 0.075, y, z), _mat(col, 0.35, col, energy), false)
	var mm := _mat(frame_col, 0.8)
	_box(Vector3(0.075, h, 0.045), Vector3(face_x + dir * 0.092, y, z), mm, false)
	_box(Vector3(0.075, 0.045, w), Vector3(face_x + dir * 0.092, y + h * 0.10, z), mm, false)
	if sill:
		_box(Vector3(0.22, 0.08, w + 0.36), Vector3(face_x + dir * 0.10, y - h * 0.5 - 0.15, z), _mat(Color("#3a4364"), 0.75), false)
	if halo > 0.0:
		_halo(Vector3(face_x + dir * 0.40, y, z), Vector2(maxf(w, h) * 2.8, maxf(w, h) * 2.8), Color(col.r, col.g, col.b, halo), true, false)

func _building(face_x: float, dir: int, z0: float, z1: float, height: float, col: Color) -> void:
	var depth := 3.4
	var zc := (z0 + z1) * 0.5
	var sz := absf(z1 - z0)
	var xc := face_x - float(dir) * depth * 0.5
	_box(Vector3(depth, height, sz), Vector3(xc, height * 0.5, zc), _mat(col, 0.93), true)

func _ledge(face_x: float, dir: int, z0: float, z1: float, y: float, col: Color) -> void:
	var zc := (z0 + z1) * 0.5
	var sz := absf(z1 - z0) * 0.99
	_box(Vector3(0.30, 0.15, sz), Vector3(face_x + dir * 0.12, y, zc), _mat(col, 0.85), true)
	_box(Vector3(0.12, 0.09, sz), Vector3(face_x + dir * 0.05, y - 0.12, zc), _mat(col.darkened(0.25), 0.9), false)

func _door(face_x: float, dir: int, z: float, y: float, w: float, h: float, col: Color) -> void:
	_box(Vector3(0.06, h + 0.18, w + 0.18), Vector3(face_x + dir * 0.04, y, z), _mat(Color("#161b2e"), 0.85), false)
	_box(Vector3(0.06, h, w), Vector3(face_x + dir * 0.075, y, z), _mat(col, 0.55), false)
	_box(Vector3(0.075, 0.10, w + 0.24), Vector3(face_x + dir * 0.085, y + h * 0.5 + 0.10, z), _mat(Color("#39415f"), 0.7), false)
	_sphere_p(self, 0.035, Vector3(face_x + dir * 0.115, y - 0.05, z + w * 0.32), _mat(Color("#d9b45a"), 0.35, Color("#d9b45a"), 0.4), Vector3.ONE, false)

func _awning(face_x: float, dir: int, z: float, y: float, w: float, depth: float, col: Color) -> void:
	var rot := Vector3(0, 0, -0.30 if dir > 0 else 0.30)
	_box(Vector3(depth, 0.09, w), Vector3(face_x + dir * depth * 0.45, y, z), _mat(col, 0.8), true, rot)
	_box(Vector3(0.05, 0.22, w), Vector3(face_x + dir * depth * 0.88, y - 0.16, z), _mat(col.darkened(0.3), 0.8), false)

func _lamp_fixture(x: float, y: float, z: float, col: Color, halo_scale := 1.0) -> void:
	var iron := _mat(Color("#171624"), 0.65)
	# cap, knob, glass body, base collar, hot core
	_cyl_p(self, 0.035, 0.155, 0.13, Vector3(x, y + 0.135, z), iron, Vector3.ZERO, false)
	_sphere_p(self, 0.035, Vector3(x, y + 0.215, z), iron, Vector3.ONE, false)
	_box(Vector3(0.15, 0.22, 0.15), Vector3(x, y, z), _mat(col, 0.3, col, 5.5), false)
	_cyl_p(self, 0.085, 0.095, 0.05, Vector3(x, y - 0.135, z), iron, Vector3.ZERO, false)
	_sphere_p(self, 0.055, Vector3(x, y, z), _mat(col, 0.2, col, 10.0), Vector3.ONE, false)
	# corner ribs
	for sx in [-1.0, 1.0]:
		for sz in [-1.0, 1.0]:
			_box(Vector3(0.022, 0.235, 0.022), Vector3(x + sx * 0.075, y, z + sz * 0.075), iron, false)
	_halo(Vector3(x, y, z), Vector2(3.6, 3.6) * halo_scale, Color(col.r, col.g, col.b, 0.20), true, true)
	_halo(Vector3(x, y, z), Vector2(1.55, 1.55) * halo_scale, Color(col.r, col.g, col.b, 0.72), true, true)

func _wall_lamp(face_x: float, dir: int, z: float, y: float, reach: float, col: Color, energy: float, rng_range: float, halo_scale := 1.0) -> void:
	var lx := face_x + float(dir) * reach
	var iron := _mat(Color("#171624"), 0.65)
	# wall plate, bracket arm, hanger
	_box(Vector3(0.05, 0.34, 0.16), Vector3(face_x + dir * 0.03, y + 0.42, z), iron, false)
	_box(Vector3(reach + 0.10, 0.05, 0.05), Vector3(face_x + dir * (reach * 0.5 + 0.04), y + 0.44, z), iron, false)
	_box(Vector3(0.04, 0.30, 0.04), Vector3(lx, y + 0.28, z), iron, false)
	# curved brace
	_segment(Vector3(face_x + dir * 0.05, y + 0.12, z), Vector3(face_x + dir * reach * 0.62, y + 0.42, z), 0.022, iron)
	_lamp_fixture(lx, y, z, col, halo_scale)
	var omni := OmniLight3D.new()
	omni.position = Vector3(lx, y - 0.05, z)
	omni.light_color = col
	omni.light_energy = energy
	omni.omni_range = rng_range
	omni.omni_attenuation = 1.3
	add_child(omni)

func _poster(cx: float, cy: float, w: float, h: float, base: Color, accent: Color, paper: Color) -> void:
	var z := -6.52
	_box(Vector3(w, h, 0.06), Vector3(cx, cy, z), _mat(base, 0.88), false)
	var bm := _mat(accent, 0.6, accent, 0.18)
	var bw := 0.045
	_box(Vector3(w, bw, 0.03), Vector3(cx, cy + h * 0.5 - bw * 0.5, z + 0.04), bm, false)
	_box(Vector3(w, bw, 0.03), Vector3(cx, cy - h * 0.5 + bw * 0.5, z + 0.04), bm, false)
	_box(Vector3(bw, h, 0.03), Vector3(cx - w * 0.5 + bw * 0.5, cy, z + 0.04), bm, false)
	_box(Vector3(bw, h, 0.03), Vector3(cx + w * 0.5 - bw * 0.5, cy, z + 0.04), bm, false)
	# corner pins
	for sx in [-1.0, 1.0]:
		for sy in [-1.0, 1.0]:
			_sphere_p(self, 0.028, Vector3(cx + sx * (w * 0.5 - 0.11), cy + sy * (h * 0.5 - 0.11), z + 0.06), _mat(Color("#c9a24a"), 0.3, Color("#c9a24a"), 0.3), Vector3.ONE, false)

func _tape(z: float, y: float, rz_deg: float, phase: float) -> void:
	var piv := Node3D.new()
	piv.position = Vector3(0.1, y, z)
	piv.rotation_degrees.z = rz_deg
	add_child(piv)
	_box_p(piv, Vector3(6.4, 0.155, 0.025), Vector3(0, 0, 0), _mat(Color("#f1c84b"), 0.55, Color("#c99a1e"), 0.45), false)
	_box_p(piv, Vector3(6.4, 0.014, 0.032), Vector3(0, 0.072, 0.004), _mat(Color("#2a2418"), 0.8), false)
	_box_p(piv, Vector3(6.4, 0.014, 0.032), Vector3(0, -0.072, 0.004), _mat(Color("#2a2418"), 0.8), false)
	for i in range(5):
		var lx := -2.3 + float(i) * 1.15 + phase
		var l := _label_node("POLIZEI", Vector3(lx, 0.0, 0.022), Color("#18171d"), 60, 0.0024)
		piv.add_child(l)

# ---------------------------------------------------------------- build
func _ready() -> void:
	start_t = float(OS.get_environment("TEST_START")) if OS.get_environment("TEST_START") != "" else 0.0
	glow_tex = _glow_tex()
	ring_tex = _ring_tex()
	_load_font()
	_load_camera()
	_build_env()
	_build_lights()
	_build_floor()
	_build_side_walls()
	_build_back_wall()
	_build_street_dressing()
	_build_weather()
	_build_camera()
	_apply_time(start_t)

func _build_env() -> void:
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color("#060a1a")
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("#3c4f92")
	env.ambient_light_energy = 0.55
	env.set("tonemap_mode", 2)
	env.set("tonemap_exposure", 1.05)
	env.set("glow_enabled", true)
	env.set("glow_intensity", 1.15)
	env.set("glow_bloom", 0.28)
	env.set("glow_hdr_threshold", 0.88)
	env.set("glow_blend_mode", 1)
	env.set("fog_enabled", true)
	env.set("fog_light_color", Color("#1b2b50"))
	env.set("fog_density", 0.016)
	env.set("fog_sky_affect", 0.35)
	env.set("adjustment_enabled", true)
	env.set("adjustment_contrast", 1.10)
	env.set("adjustment_saturation", 1.16)
	env.set("adjustment_brightness", 1.02)
	var we := WorldEnvironment.new()
	we.environment = env
	add_child(we)

func _build_lights() -> void:
	var moon := DirectionalLight3D.new()
	moon.rotation_degrees = Vector3(-52, -32, 0)
	moon.light_color = Color("#7fa4ff")
	moon.light_energy = 0.5
	moon.shadow_enabled = true
	add_child(moon)
	# cool kicker from the back right: rims the wet roofs and the cobbles
	var kicker := OmniLight3D.new()
	kicker.position = Vector3(1.3, 6.4, -4.2)
	kicker.light_color = Color("#4f8dff")
	kicker.light_energy = 1.4
	kicker.omni_range = 12.0
	kicker.omni_attenuation = 1.5
	add_child(kicker)

func _build_floor() -> void:
	var cob := StandardMaterial3D.new()
	cob.albedo_texture = _cobble_tex()
	cob.albedo_color = Color("#d6dcf4")
	cob.roughness = 0.30
	cob.metallic = 0.10
	cob.metallic_specular = 0.85
	cob.uv1_scale = Vector3(7, 17, 1)
	cob.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	var fmi := MeshInstance3D.new()
	var pm := PlaneMesh.new()
	pm.size = Vector2(16, 36)
	fmi.mesh = pm
	fmi.material_override = cob
	fmi.position = Vector3(0, 0, -4.0)
	add_child(fmi)

	# Wet-floor light streaks / pools (additive, just above the cobbles)
	_floor_glow(Vector3(0.15, 0, 1.6), Vector2(1.6, 5.2), Color(1.0, 0.70, 0.36, 0.42))     # overhead lantern pool
	_floor_glow(Vector3(0.15, 0, 2.3), Vector2(0.55, 3.4), Color(1.0, 0.76, 0.42, 0.36))
	_floor_glow(Vector3(0.3, 0, -0.2), Vector2(4.2, 9.0), Color(0.30, 0.40, 0.78, 0.10))      # cool general sheen
	_floor_glow(Vector3(1.35, 0, -4.0), Vector2(1.25, 4.4), Color(1.0, 0.66, 0.33, 0.46))     # right wall lantern streak
	_floor_glow(Vector3(-1.35, 0, -4.0), Vector2(1.25, 4.4), Color(1.0, 0.66, 0.33, 0.46))    # left wall lantern streak
	_floor_glow(Vector3(1.15, 0, -3.3), Vector2(1.05, 3.6), Color(1.0, 0.72, 0.42, 0.30))     # right shop window
	_floor_glow(Vector3(-1.10, 0, -3.2), Vector2(1.0, 3.4), Color(1.0, 0.72, 0.42, 0.30))     # left shop window
	_floor_glow(Vector3(0.12, 0, -4.9), Vector2(1.55, 4.6), Color(1.0, 0.76, 0.44, 0.42))     # archway spill
	_floor_glow(Vector3(1.45, 0, -3.5), Vector2(0.55, 3.2), Color(0.32, 0.88, 1.0, 0.34))     # HOTEL neon cyan
	_floor_glow(Vector3(-1.45, 0, -4.3), Vector2(0.50, 2.4), Color(1.0, 0.38, 0.68, 0.26))    # BAR neon pink
	_floor_glow(Vector3(1.5, 0, -5.1), Vector2(0.85, 2.6), Color(0.34, 0.90, 1.0, 0.24))      # cyan upper window

func _build_side_walls() -> void:
	# ---------------- left side (dir = +1: alley is on the +X side of the wall face)
	var LX0 := -1.92
	var LX1 := -1.98
	var LX2 := -2.08
	var LX3 := -2.16
	_building(LX0, 1, 6.0, 12.5, 8.2, Color("#241f37"))
	_building(LX1, 1, 1.2, 6.0, 8.6, Color("#2a2641"))
	_building(LX2, 1, -2.2, 1.2, 7.9, Color("#342840"))
	_building(LX3, 1, -6.7, -2.2, 9.2, Color("#202b46"))
	_ledge(LX1, 1, 1.2, 6.0, 4.15, Color("#3d4568"))
	_ledge(LX2, 1, -2.2, 1.2, 4.05, Color("#463a5c"))
	_ledge(LX3, 1, -6.7, -2.2, 4.20, Color("#303b5e"))
	# multicolour plaster sections on the far (visible) left wall
	_box(Vector3(0.05, 0.55, 4.45), Vector3(LX3 + 0.03, 0.30, -4.45), _mat(Color("#28335a"), 0.9), false)
	# windows: L2
	_wall_window(LX2, 1, -1.40, 5.30, 1.00, 1.35, Color("#ffbe66"), 2.0, Color("#1a2036"), 0.20)
	_wall_window(LX2, 1, 0.30, 5.30, 1.00, 1.35, Color("#465a92"), 0.55, Color("#1a2036"), 0.0)
	_wall_window(LX2, 1, -1.00, 1.95, 1.45, 1.40, Color("#ffb65c"), 1.8, Color("#1c2a3c"), 0.20)
	_awning(LX2, 1, -1.00, 2.86, 1.95, 0.55, Color("#1f5a66"))
	_door(LX2, 1, 0.55, 1.30, 0.95, 2.35, Color("#14283a"))
	# windows: L3
	_wall_window(LX3, 1, -3.20, 5.20, 1.05, 1.40, Color("#ffc06a"), 2.2, Color("#161d33"), 0.24)
	_wall_window(LX3, 1, -5.00, 5.20, 1.05, 1.40, Color("#7fe6ff"), 1.7, Color("#161d33"), 0.20)
	_wall_window(LX3, 1, -4.10, 7.05, 0.95, 1.20, Color("#465a92"), 0.6, Color("#141a2e"), 0.0)
	_wall_window(LX3, 1, -5.80, 7.05, 0.95, 1.20, Color("#ffb65c"), 1.1, Color("#141a2e"), 0.08)
	_wall_window(LX3, 1, -5.00, 1.88, 1.40, 1.40, Color("#79dcf2"), 1.0, Color("#16263c"), 0.10)
	_wall_window(LX3, 1, -3.45, 1.92, 1.25, 1.35, Color("#2c3c62"), 0.30, Color("#162036"), 0.0)
	# shutter slats over the dark shop window
	for i in range(5):
		_box(Vector3(0.05, 0.045, 1.18), Vector3(LX3 + 0.115, 1.45 + float(i) * 0.22, -3.45), _mat(Color("#1f2a48"), 0.6), false)
	_door(LX3, 1, -2.80, 1.30, 0.95, 2.35, Color("#162c40"))
	# drainpipe
	_cyl_p(self, 0.065, 0.065, 7.6, Vector3(LX3 + 0.09, 3.9, -2.28), _mat(Color("#131a2e"), 0.55, Color(0, 0, 0), 0.0, 0.3, 0.7), Vector3.ZERO, false, 10)
	for yy in [1.6, 3.4, 5.2]:
		_box(Vector3(0.16, 0.07, 0.17), Vector3(LX3 + 0.08, yy, -2.28), _mat(Color("#1a2238"), 0.6), false)

	# ---------------- right side (dir = -1: alley is on the -X side of the wall face)
	var RX0 := 1.92
	var RX1 := 1.98
	var RX2 := 2.08
	var RX3 := 2.16
	_building(RX0, -1, 6.0, 12.5, 8.3, Color("#221e35"))
	_building(RX1, -1, 1.2, 6.0, 9.0, Color("#272c48"))
	_building(RX2, -1, -2.2, 1.2, 8.2, Color("#302640"))
	_building(RX3, -1, -6.7, -2.2, 9.6, Color("#1e2841"))
	_ledge(RX1, -1, 1.2, 6.0, 4.20, Color("#394366"))
	_ledge(RX2, -1, -2.2, 1.2, 4.00, Color("#423858"))
	_ledge(RX3, -1, -6.7, -2.2, 4.25, Color("#2c385c"))
	_box(Vector3(0.05, 0.55, 4.45), Vector3(RX3 - 0.03, 0.30, -4.45), _mat(Color("#253159"), 0.9), false)
	# windows: R1
	_wall_window(RX1, -1, 2.30, 5.60, 1.00, 1.35, Color("#ffbe66"), 1.9, Color("#191f35"), 0.16)
	_wall_window(RX1, -1, 4.40, 5.60, 1.00, 1.35, Color("#465a92"), 0.5, Color("#191f35"), 0.0)
	# windows: R2
	_wall_window(RX2, -1, -1.50, 5.35, 1.05, 1.40, Color("#ffbf6a"), 2.1, Color("#181e34"), 0.22)
	_wall_window(RX2, -1, 0.20, 5.35, 1.00, 1.35, Color("#7fe6ff"), 1.4, Color("#181e34"), 0.12)
	_wall_window(RX2, -1, -1.05, 1.95, 1.50, 1.42, Color("#86e8ff"), 1.6, Color("#16283e"), 0.18)
	_awning(RX2, -1, -1.05, 2.86, 2.00, 0.55, Color("#6e2740"))
	_door(RX2, -1, 0.55, 1.30, 0.95, 2.35, Color("#14283a"))
	# windows: R3
	_wall_window(RX3, -1, -3.10, 5.25, 1.05, 1.40, Color("#7fe6ff"), 2.3, Color("#151c32"), 0.28)
	_wall_window(RX3, -1, -4.95, 5.25, 1.05, 1.40, Color("#ffc06a"), 1.9, Color("#151c32"), 0.20)
	_wall_window(RX3, -1, -3.95, 7.10, 0.95, 1.20, Color("#ffb65c"), 1.1, Color("#131a2e"), 0.08)
	_wall_window(RX3, -1, -5.65, 7.10, 0.95, 1.20, Color("#465a92"), 0.55, Color("#131a2e"), 0.0)
	_wall_window(RX3, -1, -3.30, 1.92, 1.50, 1.45, Color("#ffbf66"), 2.0, Color("#192336"), 0.22)
	_awning(RX3, -1, -3.30, 2.88, 2.05, 0.58, Color("#24505c"))
	_door(RX3, -1, -5.15, 1.30, 0.95, 2.35, Color("#182c40"))
	# drainpipe
	_cyl_p(self, 0.065, 0.065, 7.8, Vector3(RX3 - 0.09, 4.0, -2.30), _mat(Color("#131a2e"), 0.55, Color(0, 0, 0), 0.0, 0.3, 0.7), Vector3.ZERO, false, 10)
	for yy in [1.6, 3.4, 5.2, 7.0]:
		_box(Vector3(0.16, 0.07, 0.17), Vector3(RX3 - 0.08, yy, -2.30), _mat(Color("#1a2238"), 0.6), false)

func _build_back_wall() -> void:
	# main facade at z = -6.55 (face), 6.7 D tall so a strip of night sky + towers shows above
	_box(Vector3(11.2, 6.7, 0.7), Vector3(0.6, 3.35, -6.90), _mat(Color("#1c2540"), 0.93), true)
	_box(Vector3(11.4, 0.26, 1.05), Vector3(0.6, 6.66, -6.80), _mat(Color("#2c3556"), 0.85), true)
	_box(Vector3(11.4, 0.18, 0.30), Vector3(0.6, 0.42, -6.48), _mat(Color("#273150"), 0.9), false)
	# brick pilasters
	for px in [-3.3, -2.62, 2.85, 3.55]:
		_box(Vector3(0.26, 6.3, 0.14), Vector3(px, 3.25, -6.50), _mat(Color("#232e4c"), 0.9), false)

	# towers behind (skyline) + tiny lit windows
	_box(Vector3(4.2, 10.6, 2.0), Vector3(-2.6, 5.3, -9.3), _mat(Color("#0e1528"), 0.95), false)
	_box(Vector3(4.8, 11.6, 2.0), Vector3(2.9, 5.8, -9.5), _mat(Color("#101a30"), 0.95), false)
	_box(Vector3(1.9, 9.6, 2.0), Vector3(0.9, 4.8, -9.8), _mat(Color("#0b1222"), 0.95), false)
	for wt in [[-3.5, 7.18, 1.2, Color("#ffbe66")], [-2.3, 7.62, 1.1, Color("#7fe6ff")], [-3.1, 8.05, 0.9, Color("#ffbe66")],
			[1.9, 7.20, 1.2, Color("#ffbe66")], [3.2, 7.58, 1.0, Color("#7fe6ff")], [3.9, 8.05, 0.9, Color("#ffbe66")], [2.6, 8.40, 0.8, Color("#ffd08a")]]:
		var wc: Color = wt[3]
		_box(Vector3(0.28, 0.42, 0.05), Vector3(float(wt[0]), float(wt[1]), -8.28 if float(wt[0]) < 1.5 else -8.48), _mat(wc, 0.4, wc, float(wt[2])), false)

	# ---------------- archway (center x = 0.12, opening radius 0.85, spring line y = 2.65)
	var cx := 0.12
	var cy := 2.65
	var dark := _mat(Color("#04060e"), 0.95)
	_box(Vector3(1.70, 2.65, 0.24), Vector3(cx, 1.325, -6.50), dark, false)
	_cyl_p(self, 0.85, 0.85, 0.24, Vector3(cx, cy, -6.50), dark, Vector3(PI * 0.5, 0, 0), false, 32)
	# stone jambs + voussoirs
	var stone := _mat(Color("#39425f"), 0.85)
	var stone_d := _mat(Color("#2b3350"), 0.88)
	_box(Vector3(0.24, 2.65, 0.34), Vector3(cx - 0.86, 1.325, -6.42), stone, false)
	_box(Vector3(0.24, 2.65, 0.34), Vector3(cx + 0.86, 1.325, -6.42), stone, false)
	_box(Vector3(0.36, 0.18, 0.40), Vector3(cx - 0.86, 2.62, -6.42), stone_d, false)
	_box(Vector3(0.36, 0.18, 0.40), Vector3(cx + 0.86, 2.62, -6.42), stone_d, false)
	for k in range(9):
		var ang := PI * float(k) / 8.0
		var bx := cx + 0.94 * cos(ang)
		var by := cy + 0.94 * sin(ang)
		var m := stone if k % 2 == 0 else stone_d
		_box(Vector3(0.27, 0.25, 0.38), Vector3(bx, by, -6.42), m, false, Vector3(0, 0, ang + PI * 0.5))
	# warm depth inside the archway
	_sphere_p(self, 0.10, Vector3(cx, 2.15, -6.42), _mat(Color("#ffcf85"), 0.3, Color("#ffcf85"), 8.0), Vector3.ONE, false)
	_halo(Vector3(cx, 2.05, -6.30), Vector2(2.6, 2.6), Color(1.0, 0.72, 0.42, 0.42), true, true)
	_halo(Vector3(cx, 1.40, -6.28), Vector2(1.6, 2.2), Color(1.0, 0.66, 0.36, 0.30), true, true)
	var arch_l := OmniLight3D.new()
	arch_l.position = Vector3(cx, 2.2, -5.8)
	arch_l.light_color = Color("#ffcf85")
	arch_l.light_energy = 2.0
	arch_l.omni_range = 8.5
	arch_l.omni_attenuation = 1.35
	add_child(arch_l)

	# ---------------- posters flanking the arch
	_poster(-1.52, 4.85, 1.45, 1.90, Color("#16223e"), Color("#d9a84c"), Color("#f2e8cc"))
	var pz := -6.52 + 0.055
	_label("POLIZEI", Vector3(-1.52, 5.64, pz), Color(1.15, 0.88, 0.48), 34, 0.0040)
	_label("TATORT", Vector3(-1.52, 5.28, pz), Color(1.45, 1.10, 0.60), 86, 0.0040, 6, Color("#3a2410"))
	_box(Vector3(1.02, 0.024, 0.02), Vector3(-1.52, 5.055, pz), _mat(Color("#d9a84c"), 0.5, Color("#d9a84c"), 0.4), false)
	_label("40", Vector3(-1.52, 4.66, pz), Color(1.28, 1.20, 1.02), 128, 0.0052, 8, Color("#0c1322"))
	_label("FÄLLE", Vector3(-1.52, 4.21, pz), Color(1.18, 0.90, 0.50), 58, 0.0044)
	_label("NACHTREVIER", Vector3(-1.52, 4.01, pz), Color(0.62, 0.72, 0.90), 26, 0.0036)

	_poster(1.76, 4.85, 1.45, 1.90, Color("#0e2634"), Color("#59e0f0"), Color("#eef6f8"))
	var pz2 := -6.52 + 0.055
	_label("GESUCHT", Vector3(1.76, 5.64, pz2), Color(0.62, 1.35, 1.55), 34, 0.0040)
	_label("UNBEKANNT?", Vector3(1.76, 5.32, pz2), Color(0.55, 1.42, 1.72), 62, 0.0034, 6, Color("#062430"))
	_label("?", Vector3(1.76, 4.64, pz2), Color(1.45, 1.08, 0.52), 210, 0.0054, 8, Color("#20180a"))
	_label("HINWEISE AN DIE POLIZEI", Vector3(1.76, 4.04, pz2), Color(0.72, 0.88, 0.94), 26, 0.0033)

	# ---------------- neon sign NACHTBAR above the arch
	_box(Vector3(1.62, 0.46, 0.07), Vector3(cx, 4.56, -6.46), _mat(Color("#0c1220"), 0.7), false)
	var gold := Color("#ffb14a")
	var gm := _mat(gold, 0.35, gold, 4.5)
	_box(Vector3(1.62, 0.035, 0.035), Vector3(cx, 4.80, -6.41), gm, false)
	_box(Vector3(1.62, 0.035, 0.035), Vector3(cx, 4.32, -6.41), gm, false)
	_box(Vector3(0.035, 0.48, 0.035), Vector3(cx - 0.81, 4.56, -6.41), gm, false)
	_box(Vector3(0.035, 0.48, 0.035), Vector3(cx + 0.81, 4.56, -6.41), gm, false)
	_label("NACHTBAR", Vector3(cx, 4.56, -6.40), Color(2.2, 1.45, 0.62), 74, 0.0037, 10, Color("#5a2c08"))
	_halo(Vector3(cx, 4.56, -6.36), Vector2(2.9, 1.25), Color(1.0, 0.66, 0.30, 0.30), false, true)

	# ---------------- blade neon sign HOTEL on the right wall (faces the camera, +Z)
	var sx := 1.71
	var sy := 5.45
	var sz := -3.45
	_box(Vector3(0.58, 2.2, 0.08), Vector3(sx, sy, sz), _mat(Color("#0a111f"), 0.7), false)
	var arm := _mat(Color("#171624"), 0.65)
	_box(Vector3(0.80, 0.05, 0.05), Vector3(sx + 0.30, sy + 1.02, sz), arm, false)
	_box(Vector3(0.80, 0.05, 0.05), Vector3(sx + 0.30, sy - 1.02, sz), arm, false)
	var cyan := Color("#5fe0ff")
	var cmat := _mat(cyan, 0.3, cyan, 5.0)
	_box(Vector3(0.035, 2.2, 0.035), Vector3(sx - 0.255, sy, sz + 0.055), cmat, false)
	_box(Vector3(0.035, 2.2, 0.035), Vector3(sx + 0.255, sy, sz + 0.055), cmat, false)
	_box(Vector3(0.56, 0.035, 0.035), Vector3(sx, sy + 1.08, sz + 0.055), cmat, false)
	_box(Vector3(0.56, 0.035, 0.035), Vector3(sx, sy - 1.08, sz + 0.055), cmat, false)
	_label("H\nO\nT\nE\nL", Vector3(sx, sy, sz + 0.06), Color(0.55, 1.78, 2.25), 64, 0.0050, 10, Color("#053048"))
	_halo(Vector3(sx, sy, sz + 0.12), Vector2(2.3, 3.4), Color(0.30, 0.82, 1.0, 0.24), false, true)
	_halo(Vector3(sx, sy, sz + 0.14), Vector2(1.0, 2.5), Color(0.40, 0.90, 1.0, 0.30), false, true)
	var cyan_l := OmniLight3D.new()
	cyan_l.position = Vector3(sx - 0.35, 5.1, sz + 0.35)
	cyan_l.light_color = Color("#48d4ff")
	cyan_l.light_energy = 2.0
	cyan_l.omni_range = 8.0
	cyan_l.omni_attenuation = 1.45
	add_child(cyan_l)

	# ---------------- blade neon sign BAR on the left wall
	var bx := -1.84
	var by := 5.05
	var bz := -4.30
	_box(Vector3(0.60, 0.95, 0.08), Vector3(bx, by, bz), _mat(Color("#0d0c1a"), 0.7), false)
	_box(Vector3(0.56, 0.05, 0.05), Vector3(bx - 0.06, by + 0.42, bz), arm, false)
	_box(Vector3(0.56, 0.05, 0.05), Vector3(bx - 0.06, by - 0.42, bz), arm, false)
	var pink := Color("#ff5c9e")
	var pmat := _mat(pink, 0.3, pink, 5.0)
	_box(Vector3(0.035, 0.95, 0.035), Vector3(bx - 0.265, by, bz + 0.055), pmat, false)
	_box(Vector3(0.035, 0.95, 0.035), Vector3(bx + 0.265, by, bz + 0.055), pmat, false)
	_box(Vector3(0.565, 0.035, 0.035), Vector3(bx, by + 0.455, bz + 0.055), pmat, false)
	_box(Vector3(0.565, 0.035, 0.035), Vector3(bx, by - 0.455, bz + 0.055), pmat, false)
	_label("BAR", Vector3(bx, by, bz + 0.06), Color(2.2, 0.62, 1.15), 68, 0.0042, 10, Color("#4a0a26"))
	_halo(Vector3(bx, by, bz + 0.12), Vector2(1.6, 1.9), Color(1.0, 0.35, 0.62, 0.24), false, true)
	var pink_l := OmniLight3D.new()
	pink_l.position = Vector3(bx + 0.35, by - 0.1, bz + 0.35)
	pink_l.light_color = Color("#ff5c9e")
	pink_l.light_energy = 1.1
	pink_l.omni_range = 5.5
	pink_l.omni_attenuation = 1.5
	add_child(pink_l)

	# ---------------- POLIZEI tape across the alley
	_tape(-1.85, 1.12, 4.0, 0.25)
	_tape(-2.55, 1.48, -2.5, 0.0)
	_tape(-3.25, 1.84, -4.5, 0.5)

	# ---------------- overhead cables
	var cab := _mat(Color("#0b0f1c"), 0.7)
	_segment(Vector3(-2.0, 5.55, -1.6), Vector3(2.05, 5.85, -1.6), 0.018, cab)
	_segment(Vector3(-2.05, 5.95, -3.9), Vector3(2.10, 6.15, -3.9), 0.016, cab)
	_segment(Vector3(-2.0, 4.9, -5.2), Vector3(2.10, 5.3, -5.2), 0.018, cab)
	_segment(Vector3(-2.0, 5.6, 0.6), Vector3(2.0, 5.4, 0.9), 0.018, cab)
	# a string of tiny warm bulbs on the cable at z=-1.6
	for i in range(7):
		var u := float(i) / 6.0
		var bp := Vector3(-2.0 + 4.05 * u, 5.55 + 0.30 * u - 0.12 * sin(u * PI), -1.6)
		_sphere_p(self, 0.045, bp, _mat(Color("#ffd28a"), 0.3, Color("#ffd28a"), 8.0), Vector3.ONE, false)
		_halo(bp, Vector2(0.55, 0.55), Color(1.0, 0.76, 0.42, 0.55), true, true)

func _build_street_dressing() -> void:
	# lanterns
	_wall_lamp(2.16, -1, -4.05, 3.98, 0.50, Color("#ffb65c"), 2.3, 9.5)
	_wall_lamp(-2.16, 1, -4.05, 3.98, 0.50, Color("#ffb65c"), 2.3, 9.5)
	# overhead lantern on cables across the alley (visible in the first half, slides out the top)
	var hx := 0.15
	var hy := 4.12
	var hz := 2.60
	var iron := _mat(Color("#171624"), 0.65)
	_segment(Vector3(-1.98, 4.62, hz), Vector3(hx, 4.36, hz), 0.016, iron)
	_segment(Vector3(1.98, 4.62, hz), Vector3(hx, 4.36, hz), 0.016, iron)
	_box(Vector3(0.04, 0.18, 0.04), Vector3(hx, 4.28, hz), iron, false)
	_lamp_fixture(hx, hy, hz, Color("#ffc46e"), 1.0)
	var lamp_l := OmniLight3D.new()
	lamp_l.position = Vector3(hx, hy - 0.15, hz)
	lamp_l.light_color = Color("#ffc46e")
	lamp_l.light_energy = 2.8
	lamp_l.omni_range = 12.0
	lamp_l.omni_attenuation = 1.25
	add_child(lamp_l)

	# crates, barrel and bags along the walls (outside the actors' marks)
	var wood_a := _mat(Color("#6b4a34"), 0.88)
	var wood_b := _mat(Color("#7b583d"), 0.88)
	var wood_c := _mat(Color("#5b4030"), 0.9)
	_box(Vector3(0.86, 0.86, 0.86), Vector3(-1.50, 0.43, -0.95), wood_a, true, Vector3(0, 0.16, 0))
	_box(Vector3(0.60, 0.52, 0.60), Vector3(-1.46, 1.12, -0.90), wood_b, true, Vector3(0, -0.28, 0))
	_box(Vector3(0.70, 0.70, 0.78), Vector3(-1.58, 0.35, 0.02), wood_c, true, Vector3(0, 0.06, 0))
	# barrel with rims
	var bx := 1.62
	var bz := -1.35
	_cyl_p(self, 0.33, 0.33, 0.92, Vector3(bx, 0.46, bz), _mat(Color("#24515f"), 0.5, Color(0, 0, 0), 0.0, 0.25, 0.7), Vector3.ZERO, true, 22)
	_cyl_p(self, 0.35, 0.35, 0.055, Vector3(bx, 0.24, bz), _mat(Color("#14313b"), 0.45, Color(0, 0, 0), 0.0, 0.35, 0.7), Vector3.ZERO, false, 22)
	_cyl_p(self, 0.35, 0.35, 0.055, Vector3(bx, 0.68, bz), _mat(Color("#14313b"), 0.45, Color(0, 0, 0), 0.0, 0.35, 0.7), Vector3.ZERO, false, 22)
	# bin bags
	var bag := _mat(Color("#151a2b"), 0.45)
	_sphere_p(self, 0.34, Vector3(1.58, 0.26, 0.05), bag, Vector3(1.15, 0.80, 1.0), true)
	_sphere_p(self, 0.27, Vector3(1.28, 0.21, 0.28), bag, Vector3(1.10, 0.82, 1.0), true)
	_sphere_p(self, 0.24, Vector3(1.66, 0.19, -0.30), bag, Vector3(1.05, 0.82, 1.0), true)
	# bollards near the right wall
	for bzp in [1.55, 2.35]:
		_cyl_p(self, 0.055, 0.075, 0.78, Vector3(1.62, 0.39, bzp), _mat(Color("#1a2034"), 0.5, Color(0, 0, 0), 0.0, 0.3, 0.7), Vector3.ZERO, true, 12)
		_sphere_p(self, 0.075, Vector3(1.62, 0.80, bzp), _mat(Color("#2a3350"), 0.4, Color("#ffb65c"), 0.15), Vector3.ONE, false)
	# drain grate on the cobbles
	_box(Vector3(0.95, 0.012, 0.50), Vector3(0.55, 0.012, 2.15), _mat(Color("#10152a"), 0.45, Color(0, 0, 0), 0.0, 0.5, 0.8), false)
	for i in range(5):
		_box(Vector3(0.75, 0.014, 0.035), Vector3(0.55, 0.016, 1.97 + float(i) * 0.09), _mat(Color("#04060d"), 0.9), false)

func _build_weather() -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = 20261223
	# rain streaks (shared billboard quad + additive material)
	var rm := _add_mat(glow_tex, Color(0.62, 0.80, 1.0, 0.42), true, false)
	# use a crisp streak texture instead of the soft glow
	var st := Image.create(8, 64, false, Image.FORMAT_RGBA8)
	for y in 64:
		for x in 8:
			var ax := clampf(1.0 - absf(float(x) - 3.5) / 3.5, 0.0, 1.0)
			var ay := clampf(1.0 - absf(float(y) - 31.5) / 31.5, 0.0, 1.0)
			st.set_pixel(x, y, Color(1, 1, 1, ax * ax * pow(ay, 0.6)))
	rm.albedo_texture = ImageTexture.create_from_image(st)
	var rq := QuadMesh.new()
	rq.size = Vector2(0.022, 0.62)
	rq.material = rm
	for i in range(150):
		var mi := MeshInstance3D.new()
		mi.mesh = rq
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(mi)
		rain_nodes.append(mi)
		var sx := rng.randf_range(0.65, 1.25)
		var sy := rng.randf_range(0.65, 1.55)
		mi.scale = Vector3(sx, sy, 1.0)
		rain_meta.append([rng.randf_range(-2.25, 2.25), rng.randf_range(-6.3, 3.6), rng.randf_range(0.0, 9.4), rng.randf_range(9.0, 13.5), sy])

	# dust motes in the lamplight
	var dm := _add_mat(glow_tex, Color(1.0, 0.84, 0.58, 0.55), true, false)
	var dq := QuadMesh.new()
	dq.size = Vector2(0.05, 0.05)
	dq.material = dm
	for i in range(46):
		var mi := MeshInstance3D.new()
		mi.mesh = dq
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(mi)
		dust_nodes.append(mi)
		var s := rng.randf_range(0.7, 1.6)
		mi.scale = Vector3(s, s, 1.0)
		dust_meta.append([rng.randf_range(-1.9, 1.9), rng.randf_range(0.5, 5.4), rng.randf_range(-5.8, 3.4), rng.randf_range(0.0, TAU), rng.randf_range(0.35, 0.8)])

	# rain ripples on the wet floor
	for i in range(34):
		var m := _add_mat(ring_tex, Color(0.66, 0.82, 1.0, 0.0), false, false)
		var rq2 := QuadMesh.new()
		rq2.size = Vector2(0.52, 0.38)
		rq2.material = m
		var mi := MeshInstance3D.new()
		mi.mesh = rq2
		mi.position = Vector3(rng.randf_range(-1.85, 1.85), 0.0135, rng.randf_range(-5.9, 3.9))
		mi.rotation.x = -PI * 0.5
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(mi)
		ripple_nodes.append(mi)
		ripple_mats.append(m)
		ripple_meta.append([rng.randf_range(0.55, 1.05), rng.randf()])

func _build_camera() -> void:
	cam = Camera3D.new()
	cam.fov = 35.0
	cam.near = 0.1
	cam.far = 150.0
	cam.keep_aspect = Camera3D.KEEP_HEIGHT
	cam.current = true
	add_child(cam)

func _load_camera() -> void:
	cam_keys = []
	var f := FileAccess.open("res://camera.json", FileAccess.READ)
	if f == null:
		push_warning("camera.json not found next to the Godot project")
		return
	var data = JSON.parse_string(f.get_as_text())
	if typeof(data) == TYPE_DICTIONARY and data.has("keys"):
		cam_keys = data["keys"]
		print("HD2D: camera keys: ", cam_keys.size())

# ---------------------------------------------------------------- camera path (engine camera_moves.path Hermite spline)
func _key_val(k: Dictionary) -> Array:
	var p: Array = k["pos"]
	var tg: Array = k["target"]
	return [float(p[0]), float(p[1]), float(p[2]), float(tg[0]), float(tg[1]), float(tg[2]), float(k.get("fov", 26.0)), float(k.get("roll", 0.0)), float(k.get("shake", 0.0)), float(k.get("walk", 0.0))]

func _slope(idx: int, j: int, V: Dictionary) -> float:
	var n := cam_keys.size()
	if cam_keys[idx].get("stop", false):
		return 0.0
	if idx == 0:
		var h1: float = float(cam_keys[1]["t"]) - float(cam_keys[0]["t"])
		return (V[1][j] - V[0][j]) / h1
	if idx == n - 1:
		var h0: float = float(cam_keys[n - 1]["t"]) - float(cam_keys[n - 2]["t"])
		return (V[n - 1][j] - V[n - 2][j]) / h0
	var ha: float = float(cam_keys[idx]["t"]) - float(cam_keys[idx - 1]["t"])
	var hb: float = float(cam_keys[idx + 1]["t"]) - float(cam_keys[idx]["t"])
	var d0: float = (V[idx][j] - V[idx - 1][j]) / ha
	var d1: float = (V[idx + 1][j] - V[idx][j]) / hb
	if d0 * d1 <= 0.0:
		return 0.0
	var w1: float = 2.0 * hb + ha
	var w2: float = hb + 2.0 * ha
	return (w1 + w2) / (w1 / d0 + w2 / d1)

func _cam_eval(t: float) -> Dictionary:
	var n := cam_keys.size()
	if n == 0:
		return {"pos": Vector3(0, 2.6, 9.5), "target": Vector3(0, 2.4, 0), "fov": 35.0, "roll": 0.0}
	if n == 1:
		var k0: Array = _key_val(cam_keys[0])
		return {"pos": Vector3(k0[0], k0[1], k0[2]), "target": Vector3(k0[3], k0[4], k0[5]), "fov": k0[6], "roll": k0[7]}
	var i := 0
	while i < n - 2 and t >= float(cam_keys[i + 1]["t"]):
		i += 1
	var lo: int = maxi(0, i - 1)
	var hi: int = mini(n - 1, i + 2)
	var V := {}
	for q in range(lo, hi + 1):
		V[q] = _key_val(cam_keys[q])
	var h: float = float(cam_keys[i + 1]["t"]) - float(cam_keys[i]["t"])
	var s: float = clampf((t - float(cam_keys[i]["t"])) / h, 0.0, 1.0)
	var s2 := s * s
	var s3 := s2 * s
	var a: Array = V[i]
	var b: Array = V[i + 1]
	var c: Array = []
	for j in range(8):
		var sl0 := _slope(i, j, V)
		var sl1 := _slope(i + 1, j, V)
		var val: float = (2.0 * s3 - 3.0 * s2 + 1.0) * a[j] + (-2.0 * s3 + 3.0 * s2) * b[j] + h * ((s3 - 2.0 * s2 + s) * sl0 + (s3 - s2) * sl1)
		c.append(val)
	return {"pos": Vector3(c[0], c[1], c[2]), "target": Vector3(c[3], c[4], c[5]), "fov": c[6], "roll": c[7]}

# ---------------------------------------------------------------- per-frame
func _apply_time(t: float) -> void:
	var C := _cam_eval(t)
	cam.position = C["pos"]
	cam.fov = C["fov"]
	cam.look_at(C["target"], Vector3.UP)
	var roll: float = C["roll"]
	if absf(roll) > 0.0001:
		cam.rotate_object_local(Vector3(0, 0, 1), -deg_to_rad(roll))

	for i in rain_nodes.size():
		var m: Array = rain_meta[i]
		var y: float = 9.7 - fposmod(float(m[2]) + float(m[3]) * t, 9.4)
		rain_nodes[i].position = Vector3(m[0], y, m[1])

	for i in dust_nodes.size():
		var d: Array = dust_meta[i]
		var ph: float = d[3]
		var sp: float = d[4]
		var dx: float = float(d[0]) + 0.24 * sin(t * sp * 0.6 + ph)
		var dy: float = float(d[1]) + 0.18 * sin(t * sp * 0.45 + ph * 1.7)
		var dz: float = float(d[2]) + 0.10 * cos(t * sp * 0.35 + ph)
		dust_nodes[i].position = Vector3(dx, dy, dz)

	for i in ripple_nodes.size():
		var r: Array = ripple_meta[i]
		var phase: float = fposmod(t * float(r[0]) + float(r[1]), 1.0)
		var sc: float = 0.30 + 1.7 * phase
		ripple_nodes[i].scale = Vector3(sc, sc, 1.0)
		var mat: StandardMaterial3D = ripple_mats[i]
		mat.albedo_color = Color(0.66, 0.82, 1.0, (1.0 - phase) * (1.0 - phase) * 0.55)

func _process(_delta: float) -> void:
	var t := start_t + float(frame) / FPS
	_apply_time(t)
	frame += 1
