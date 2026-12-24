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
var cam_shots: Array = []
var shots_loaded := false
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
# HD-2D full film: deterministic animated bits in the seven new zones
var fx_pulse: Array = []
var fx_flash: Array = []
var fx_vis: Array = []
var fx_hands: Array = []
var fx_bob: Array = []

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
	var m := _add_mat(glow_tex, Color(col.r, col.g, col.b, col.a * 0.55), false, false)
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
	_box(Vector3(0.05, h, w), Vector3(face_x + dir * 0.075, y, z), _mat(col.darkened(0.12), 0.35, col, energy * 0.60), false)
	var mm := _mat(frame_col, 0.8)
	_box(Vector3(0.075, h, 0.045), Vector3(face_x + dir * 0.092, y, z), mm, false)
	_box(Vector3(0.075, 0.045, w), Vector3(face_x + dir * 0.092, y + h * 0.10, z), mm, false)
	if sill:
		_box(Vector3(0.22, 0.08, w + 0.36), Vector3(face_x + dir * 0.10, y - h * 0.5 - 0.15, z), _mat(Color("#3a4364"), 0.75), false)
	if halo > 0.0:
		_halo(Vector3(face_x + dir * 0.28, y, z), Vector2(maxf(w, h) * 1.50, maxf(w, h) * 1.50), Color(col.r, col.g, col.b, halo * 0.55), true, false)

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
	_box(Vector3(0.15, 0.22, 0.15), Vector3(x, y, z), _mat(col, 0.3, col, 2.8), false)
	_cyl_p(self, 0.085, 0.095, 0.05, Vector3(x, y - 0.135, z), iron, Vector3.ZERO, false)
	_sphere_p(self, 0.055, Vector3(x, y, z), _mat(col, 0.2, col, 4.8), Vector3.ONE, false)
	# corner ribs
	for sx in [-1.0, 1.0]:
		for sz in [-1.0, 1.0]:
			_box(Vector3(0.022, 0.235, 0.022), Vector3(x + sx * 0.075, y, z + sz * 0.075), iron, false)
	_halo(Vector3(x, y, z), Vector2(2.3, 2.3) * halo_scale, Color(col.r, col.g, col.b, 0.10), true, false)
	_halo(Vector3(x, y, z), Vector2(1.0, 1.0) * halo_scale, Color(col.r, col.g, col.b, 0.34), true, false)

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
	_build_zone_240()
	_build_zone_270()
	_build_zone_300()
	_build_zone_330()
	_build_zone_360()
	_build_zone_390()
	_build_zone_420()
	_build_zone_450()
	_build_post()
	_build_camera()
	_apply_time(start_t)

func _build_env() -> void:
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color("#a8c6d2")
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("#8e9aa2")
	env.ambient_light_energy = 0.34
	env.set("tonemap_mode", 2)
	env.set("tonemap_exposure", 0.92)
	env.set("glow_enabled", true)
	env.set("glow_intensity", 0.45)
	env.set("glow_bloom", 0.05)
	env.set("glow_hdr_threshold", 1.12)
	env.set("glow_blend_mode", 1)
	env.set("fog_enabled", true)
	env.set("fog_light_color", Color("#b8ccd4"))
	env.set("fog_density", 0.0035)
	env.set("fog_sky_affect", 0.2)
	env.set("adjustment_enabled", true)
	env.set("adjustment_contrast", 1.14)
	env.set("adjustment_saturation", 1.05)
	env.set("adjustment_brightness", 0.96)
	var we := WorldEnvironment.new()
	we.environment = env
	add_child(we)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-48, -36, 0)
	sun.light_color = Color("#fff2d6")
	sun.light_energy = 0.45
	sun.shadow_enabled = true
	sun.directional_shadow_max_distance = 42.0
	add_child(sun)

func _load_camera() -> void:
	cam_keys = []
	cam_shots = []
	shots_loaded = false
	var f := FileAccess.open("res://camera.json", FileAccess.READ)
	if f == null:
		push_warning("camera.json not found next to the Godot project")
		return
	var data = JSON.parse_string(f.get_as_text())
	if typeof(data) == TYPE_DICTIONARY:
		if data.has("shots"):
			cam_shots = data["shots"]
			shots_loaded = true
		elif data.has("keys"):
			cam_keys = data["keys"]

func _build_camera() -> void:
	cam = Camera3D.new()
	cam.fov = 30.0
	cam.near = 0.08
	cam.far = 300.0
	cam.keep_aspect = Camera3D.KEEP_HEIGHT
	cam.current = true
	add_child(cam)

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
	if shots_loaded and cam_shots.size() > 0:
		var cur: Dictionary = cam_shots[0]
		for s in cam_shots:
			var sd: Dictionary = s
			if t >= float(sd["t0"]) - 0.000001:
				cur = sd
		cam_keys = cur["keys"]
	return _cam_eval_keys(t)

func _cam_eval_keys(t: float) -> Dictionary:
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
	_apply_post(C["pos"].x)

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
		mat.albedo_color = Color(0.66, 0.82, 1.0, (1.0 - phase) * (1.0 - phase) * 0.40)

	# ---- HD-2D full film zone effects (all pure functions of t)
	for e in fx_pulse:
		var pm: StandardMaterial3D = e[0]
		var pb: float = float(e[1])
		var psp: float = float(e[2])
		var pph: float = float(e[3])
		var pk: float = 0.88 + 0.12 * sin(t * psp + pph)
		var pc: Color = pm.albedo_color
		pm.albedo_color = Color(pc.r, pc.g, pc.b, clampf(pb * pk, 0.0, 1.0))
	for e in fx_flash:
		var fm: StandardMaterial3D = e[0]
		var fb: float = float(e[1])
		var fk: String = e[2]
		var fsp: float = float(e[3])
		var fph: float = float(e[4])
		var fv: float = 1.0
		if fk == "beacon":
			var sv: float = maxf(0.0, sin(t * fsp + fph))
			fv = 0.16 + 0.52 * sv * sv
		elif fk == "flash":
			fv = 1.0 if sin(t * fsp + fph) > 0.94 else 0.10
		elif fk == "flicker":
			fv = 0.64 + 0.30 * sin(t * fsp + fph) * sin(t * fsp * 0.43 + fph * 1.7) + 0.06 * sin(t * fsp * 2.3)
		elif fk == "blink":
			fv = 1.0 if fposmod(t * fsp + fph, 1.0) < 0.5 else 0.14
		var fc: Color = fm.albedo_color
		fm.albedo_color = Color(fc.r, fc.g, fc.b, clampf(fb * fv, 0.0, 1.0))
	for e in fx_vis:
		var ev: Dictionary = e
		var vt0: float = float(ev["t0"])
		var vt1: float = float(ev["t1"])
		var v_on: bool = t >= vt0 and t <= vt1
		var vk: float = 0.0
		if v_on:
			vk = 0.62 + 0.36 * absf(sin(t * float(ev["speed"]) + float(ev["phase"])))
		var items: Array = ev["items"]
		for it in items:
			var di: Dictionary = it
			var lbl = di.get("l")
			if lbl != null:
				var l3: Label3D = lbl
				l3.visible = v_on
				if v_on:
					var lc: Color = l3.modulate
					var la: float = float(di.get("la", 1.0))
					l3.modulate = Color(lc.r, lc.g, lc.b, clampf(vk * la, 0.0, 1.0))
			var mm = di.get("m")
			if mm != null:
				var m3: StandardMaterial3D = mm
				var mc: Color = m3.albedo_color
				var mb: float = float(di.get("b", 0.4))
				m3.albedo_color = Color(mc.r, mc.g, mc.b, mb * vk if v_on else 0.0)
			var nn = di.get("n")
			if nn != null:
				var n3: Node3D = nn
				n3.visible = v_on
	for e in fx_hands:
		var hn: Node3D = e[0]
		var hmode: String = e[1]
		var hk: float = float(e[2])
		var hb: float = float(e[3])
		if hmode == "min":
			hn.rotation.z = -t * hk
		elif hmode == "hour":
			hn.rotation.z = -t * hk + hb
		elif hmode == "spin":
			hn.rotation.z = hb + t * hk
	for e in fx_bob:
		var bn: Node3D = e[0]
		var bp: Vector3 = e[1]
		var bamp: float = float(e[2])
		var bsp: float = float(e[3])
		var bra: float = float(e[4])
		var brs: float = float(e[5])
		bn.position = Vector3(bp.x, bp.y + sin(t * bsp) * bamp, bp.z)
		bn.rotation.z = sin(t * brs) * bra

func _process(_delta: float) -> void:
	var t := start_t + float(frame) / FPS
	_apply_time(t)
	frame += 1

# ---------------------------------------------------------------- multi-zone kit (HD-2D full film)
func _tile_tex(base: Color, line: Color, alt: Color, cols: int = 8, rows: int = 8) -> ImageTexture:
	var n := 256
	var img := Image.create(n, n, false, Image.FORMAT_RGBA8)
	var tw: int = n / cols
	var th: int = n / rows
	var rng := RandomNumberGenerator.new()
	rng.seed = 4242
	for r in range(rows):
		for c in range(cols):
			var tone: float = rng.randf()
			var cc: Color = base.lerp(alt, tone * 0.35)
			if (r + c) % 2 == 1:
				cc = cc.lerp(alt, 0.16)
			cc = cc.lightened(rng.randf_range(-0.03, 0.04))
			for yy in range(th):
				for xx in range(tw):
					var col: Color = cc
					if xx < 2 or yy < 2:
						col = line
					elif xx == 2 or yy == 2:
						col = cc.lightened(0.10)
					elif xx == tw - 1 or yy == th - 1:
						col = cc.darkened(0.08)
					img.set_pixel(c * tw + xx, r * th + yy, col)
	img.generate_mipmaps()
	return ImageTexture.create_from_image(img)

func _tile_floor(zx: float, base: Color, line: Color, alt: Color, cols: int = 8, rows: int = 8, rough: float = 0.42, spec: float = 0.6) -> void:
	var m := StandardMaterial3D.new()
	m.albedo_texture = _tile_tex(base, line, alt, cols, rows)
	m.albedo_color = Color(1, 1, 1)
	m.roughness = rough
	m.metallic_specular = spec
	m.uv1_scale = Vector3(2.2, 2.2, 1)
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	var fmi := MeshInstance3D.new()
	var pm := PlaneMesh.new()
	pm.size = Vector2(16.4, 16.0)
	fmi.mesh = pm
	fmi.material_override = m
	fmi.position = Vector3(zx, 0.0, -0.2)
	add_child(fmi)

func _wall_shell(zx: float, wall_col: Color, low_col: Color, trim_col: Color, h: float = 8.4, half_w: float = 8.2) -> void:
	_box(Vector3(half_w * 2.0, h, 0.30), Vector3(zx, h * 0.5, -4.78), _mat(wall_col, 0.94), true)
	_box(Vector3(half_w * 2.0, 1.12, 0.07), Vector3(zx, 0.56, -4.60), _mat(low_col, 0.88), false)
	_box(Vector3(half_w * 2.0, 0.10, 0.12), Vector3(zx, 1.14, -4.58), _mat(trim_col, 0.8), false)
	_box(Vector3(half_w * 2.0, 0.14, 0.10), Vector3(zx, 0.07, -4.59), _mat(trim_col.darkened(0.22), 0.8), false)
	for px in [-6.2, -4.4, 4.4, 6.2]:
		_box(Vector3(0.26, h, 0.10), Vector3(zx + px, h * 0.5, -4.61), _mat(trim_col.darkened(0.12), 0.85), false)
	_box(Vector3(half_w * 2.0, 0.24, 0.22), Vector3(zx, h - 0.14, -4.58), _mat(trim_col.darkened(0.08), 0.85), false)
	_box(Vector3(half_w * 2.0, 0.18, 12.0), Vector3(zx, h, 0.2), _mat(trim_col.darkened(0.45), 0.95), false)
	for sx in [-1.0, 1.0]:
		_box(Vector3(0.26, h, 12.0), Vector3(zx + sx * half_w, h * 0.5, 0.0), _mat(wall_col.darkened(0.26), 0.94), true)

func _panel(abs_x: float, cy: float, w: float, h: float, base: Color, accent: Color, z: float = -4.53, frame_w: float = 0.05) -> void:
	_box(Vector3(w + 0.10, h + 0.10, 0.08), Vector3(abs_x, cy, z), _mat(accent.darkened(0.45), 0.8), false)
	_box(Vector3(w, h, 0.11), Vector3(abs_x, cy, z + 0.025), _mat(base, 0.88), false)
	var bm := _mat(accent, 0.5, accent, 0.28)
	var fz: float = z + 0.09
	_box(Vector3(w, frame_w, 0.035), Vector3(abs_x, cy + h * 0.5 - frame_w * 0.5, fz), bm, false)
	_box(Vector3(w, frame_w, 0.035), Vector3(abs_x, cy - h * 0.5 + frame_w * 0.5, fz), bm, false)
	_box(Vector3(frame_w, h, 0.035), Vector3(abs_x - w * 0.5 + frame_w * 0.5, cy, fz), bm, false)
	_box(Vector3(frame_w, h, 0.035), Vector3(abs_x + w * 0.5 - frame_w * 0.5, cy, fz), bm, false)

func _counter(abs_x: float, cz: float, w: float, d: float, h: float, body: Color, top: Color) -> void:
	_box(Vector3(w, h - 0.08, d), Vector3(abs_x, (h - 0.08) * 0.5 + 0.06, cz), _mat(body, 0.86), true)
	_box(Vector3(w + 0.10, 0.10, d + 0.12), Vector3(abs_x, h - 0.03, cz), _mat(top, 0.62), true)
	_box(Vector3(w + 0.04, 0.06, d + 0.04), Vector3(abs_x, 0.03, cz), _mat(body.darkened(0.35), 0.9), false)
	var np: int = maxi(1, int(round(w / 1.8)))
	for i in range(np):
		var px: float = abs_x - w * 0.5 + w * (float(i) + 0.5) / float(np)
		_box(Vector3(w / float(np) - 0.20, h - 0.42, 0.04), Vector3(px, h * 0.5 - 0.04, cz + d * 0.5 + 0.01), _mat(body.lightened(0.06), 0.82), false)

func _cabinet(abs_x: float, cz: float, w: float, h: float, d: float, col: Color) -> void:
	_box(Vector3(w, h, d), Vector3(abs_x, h * 0.5, cz), _mat(col, 0.78), true)
	_box(Vector3(w + 0.06, 0.08, d + 0.06), Vector3(abs_x, h + 0.02, cz), _mat(col.lightened(0.12), 0.7), false)
	var n: int = 3 if h > 2.2 else 2
	for i in range(n):
		var yy: float = h * (float(i) + 0.5) / float(n)
		_box(Vector3(w * 0.86, 0.025, 0.03), Vector3(abs_x, yy, cz + d * 0.5 + 0.01), _mat(col.darkened(0.35), 0.8), false)
		_box(Vector3(0.05, 0.14, 0.05), Vector3(abs_x + w * 0.34, yy, cz + d * 0.5 + 0.04), _mat(Color("#c9b27a"), 0.4), false)

func _disc(abs_x: float, y: float, z: float, r: float, col: Color, emis: Color = Color(0, 0, 0), energy: float = 0.0, segs: int = 28) -> MeshInstance3D:
	return _cyl_p(self, r, r, 0.024, Vector3(abs_x, y, z), _mat(col, 0.7, emis, energy), Vector3(PI * 0.5, 0, 0), false, segs)

func _omni(pos: Vector3, col: Color, energy: float, rng: float, atten: float = 1.3) -> OmniLight3D:
	var o := OmniLight3D.new()
	o.position = pos
	o.light_color = col
	o.light_energy = energy
	o.omni_range = rng
	o.omni_attenuation = atten
	add_child(o)
	return o

func _halo_fx(pos: Vector3, size: Vector2, col: Color, base_a: float, kind: String, speed: float, phase: float, billboard: bool = true, ndt: bool = false) -> StandardMaterial3D:
	var m := _add_mat(glow_tex, Color(col.r, col.g, col.b, base_a), billboard, ndt)
	var q := QuadMesh.new()
	q.size = size
	q.material = m
	var mi := MeshInstance3D.new()
	mi.mesh = q
	mi.position = pos
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(mi)
	if kind == "pulse":
		fx_pulse.append([m, base_a, speed, phase])
	elif kind != "static":
		fx_flash.append([m, base_a, kind, speed, phase])
	return m

func _pendant(abs_x: float, y: float, z: float, col: Color, halo_a: float, lamp_size: float = 1.0, rod_top: float = 8.32) -> void:
	_cyl_p(self, 0.028, 0.028, rod_top - y - 0.25, Vector3(abs_x, (rod_top + y + 0.25) * 0.5, z), _mat(Color("#12141f"), 0.6), Vector3.ZERO, false, 8)
	_cyl_p(self, 0.10, 0.42, 0.32, Vector3(abs_x, y + 0.18, z), _mat(Color("#1d2334"), 0.55, Color(0, 0, 0), 0.0, 0.3, 0.6), Vector3.ZERO, false, 18)
	_sphere_p(self, 0.12, Vector3(abs_x, y + 0.01, z), _mat(col, 0.25, col, 3.2), Vector3.ONE, false)
	_halo_fx(Vector3(abs_x, y, z), Vector2(2.6, 2.6) * lamp_size, col, halo_a, "pulse", 1.4, abs_x * 0.7)

func _helix_deco(abs_x: float, cy: float, height: float, z: float, col_a: Color, col_b: Color, amp: float, turns: float = 1.6, steps: int = 12) -> void:
	var ma := _mat(col_a, 0.35, col_a, 1.6)
	var mb := _mat(col_b, 0.35, col_b, 1.6)
	var mc := _mat(col_a.lerp(col_b, 0.5), 0.4, col_a.lerp(col_b, 0.5), 0.9)
	var prev_a := Vector3.ZERO
	var prev_b := Vector3.ZERO
	for i in range(steps + 1):
		var u: float = float(i) / float(steps)
		var yy: float = cy - height * 0.5 + height * u
		var ang: float = u * TAU * turns
		var xa: float = abs_x + amp * sin(ang)
		var xb: float = abs_x - amp * sin(ang)
		var za: float = z + 0.10 * cos(ang)
		var zb: float = z - 0.10 * cos(ang)
		var pa := Vector3(xa, yy, za)
		var pb := Vector3(xb, yy, zb)
		_sphere_p(self, 0.065, pa, ma, Vector3.ONE, false)
		_sphere_p(self, 0.065, pb, mb, Vector3.ONE, false)
		if i % 2 == 1:
			_segment(pa, pb, 0.018, mc)
		if i > 0:
			_segment(prev_a, pa, 0.028, ma)
			_segment(prev_b, pb, 0.028, mb)
		prev_a = pa
		prev_b = pb

func _small_swab(abs_x: float, base_y: float, z: float, tilt: float, ln: float, halo_col: Color, halo_a: float) -> void:
	var piv := Node3D.new()
	piv.position = Vector3(abs_x, base_y, z)
	piv.rotation.z = tilt
	add_child(piv)
	_cyl_p(piv, 0.035, 0.035, ln, Vector3(0, ln * 0.5, 0), _mat(Color("#e6e2d6"), 0.5), Vector3.ZERO, false, 8)
	_sphere_p(piv, 0.095, Vector3(0, ln + 0.05, 0), _mat(Color("#f7f4ea"), 0.55, Color("#dff8ff"), 0.35), Vector3(1.0, 1.25, 1.0), false)
	var tip := Vector3(abs_x - sin(tilt) * ln, base_y + cos(tilt) * ln, z + 0.06)
	_halo_fx(tip, Vector2(0.64, 0.64), halo_col, halo_a, "pulse", 2.0, abs_x * 1.3)

func _ghost_tex() -> ImageTexture:
	var w := 160
	var h := 200
	var img := Image.create(w, h, false, Image.FORMAT_RGBA8)
	for y in range(h):
		for x in range(w):
			var fx: float = float(x) + 0.5
			var fy: float = float(y) + 0.5
			var inside := false
			var dxh: float = fx - 80.0
			var dyh: float = fy - 66.0
			if dxh * dxh + dyh * dyh < 44.0 * 44.0 and fy < 104.0:
				inside = true
			var wav: float = 142.0 + 11.0 * sin((fx - 36.0) / 88.0 * TAU * 2.0)
			if fy >= 66.0 and fy <= wav and fx >= 36.0 and fx <= 124.0:
				inside = true
			if inside:
				var c := Color(0.86, 0.98, 1.0, 1.0)
				if dxh * dxh + dyh * dyh > 36.0 * 36.0 and fy < 106.0:
					c = Color(0.50, 0.94, 1.0, 1.0)
				if fx < 42.0 or fx > 118.0:
					c = Color(0.50, 0.94, 1.0, 1.0)
				img.set_pixel(x, y, c)
			else:
				img.set_pixel(x, y, Color(0.0, 0.0, 0.0, 0.0))
	for y in range(h):
		for x in range(w):
			var fx: float = float(x) + 0.5
			var fy: float = float(y) + 0.5
			var ex: float = (fx - 62.0) / 8.0
			var ey: float = (fy - 76.0) / 11.0
			var ex2: float = (fx - 98.0) / 8.0
			var ey2: float = (fy - 76.0) / 11.0
			var mx: float = (fx - 80.0) / 8.5
			var my: float = (fy - 98.0) / 5.0
			if ex * ex + ey * ey < 1.0 or ex2 * ex2 + ey2 * ey2 < 1.0:
				img.set_pixel(x, y, Color(0.04, 0.16, 0.22, 1.0))
			elif mx * mx + my * my < 1.0 and fy > 98.0:
				img.set_pixel(x, y, Color(0.04, 0.16, 0.22, 1.0))
	img.generate_mipmaps()
	return ImageTexture.create_from_image(img)

func _led(abs_x: float, y: float, z: float, col: Color, speed: float, phase: float) -> void:
	_sphere_p(self, 0.045, Vector3(abs_x, y, z), _mat(col, 0.3, col, 2.6), Vector3.ONE, false)
	_halo_fx(Vector3(abs_x, y, z + 0.05), Vector2(0.36, 0.36), col, 0.55, "blink", speed, phase)

func _beacon(abs_x: float, y: float, z: float, col: Color, phase: float) -> void:
	_cyl_p(self, 0.022, 0.022, 3.4, Vector3(abs_x, y + 1.9, z), _mat(Color("#11131c"), 0.6), Vector3.ZERO, false, 8)
	_cyl_p(self, 0.15, 0.18, 0.12, Vector3(abs_x, y - 0.06, z), _mat(Color("#1a1c26"), 0.5), Vector3.ZERO, false, 14)
	_sphere_p(self, 0.145, Vector3(abs_x, y + 0.05, z), _mat(col, 0.25, col, 3.0), Vector3(1.0, 1.2, 1.0), false)
	_halo_fx(Vector3(abs_x, y + 0.05, z + 0.06), Vector2(2.4, 2.4), col, 0.52, "beacon", 5.2, phase)
	_omni(Vector3(abs_x, y - 0.1, z + 0.4), col, 0.55, 6.5, 1.5)

func _press_camera(abs_x: float, z: float, flash_phase: float) -> void:
	var dark := _mat(Color("#22232e"), 0.6, Color(0, 0, 0), 0.0, 0.3, 0.6)
	var top := Vector3(abs_x, 1.30, z)
	for k in range(3):
		var ang: float = float(k) / 3.0 * TAU + 0.5
		_segment(top, Vector3(abs_x + cos(ang) * 0.38, 0.02, z + sin(ang) * 0.38), 0.026, dark)
	_cyl_p(self, 0.04, 0.04, 0.22, Vector3(abs_x, 1.40, z), _mat(Color("#3a3b48"), 0.5), Vector3.ZERO, false, 10)
	_box(Vector3(0.62, 0.42, 0.46), Vector3(abs_x, 1.62, z), _mat(Color("#30313e"), 0.55, Color(0, 0, 0), 0.0, 0.25, 0.6), true)
	_cyl_p(self, 0.13, 0.16, 0.34, Vector3(abs_x, 1.62, z - 0.36), _mat(Color("#181922"), 0.4, Color(0, 0, 0), 0.0, 0.4, 0.7), Vector3(PI * 0.5, 0, 0), false, 16)
	_box(Vector3(0.12, 0.12, 0.10), Vector3(abs_x, 1.92, z + 0.04), _mat(Color("#f4f0e0"), 0.4, Color("#fff6d8"), 0.6), false)
	_halo_fx(Vector3(abs_x, 1.96, z + 0.14), Vector2(1.55, 1.55), Color("#fff2cf"), 0.85, "flash", 7.3, flash_phase)

# ---------------------------------------------------------------- zone 30: three countries board (investigation room)
func _build_zone_30() -> void:
	var zx := 30.0
	var PZ := -4.38
	_tile_floor(zx, Color("#c9b68f"), Color("#8a7452"), Color("#b39c74"), 8, 8, 0.48, 0.5)
	_wall_shell(zx, Color("#d8c9a8"), Color("#8a6a4e"), Color("#5a3f30"))
	# top wall sign (compact plaque right of centre so it stays whole in every framing)
	_panel(31.25, 5.26, 2.3, 0.82, Color("#2f4a3a"), Color("#c9a24a"))
	_label("3 COUNTRIES", Vector3(31.25, 5.38, PZ), Color(1.12, 1.02, 0.80), 38, 0.0040, 5, Color("#18241c"))
	_label("GEMEINSAME ERMITTLUNG · 1993 — 2009", Vector3(31.25, 5.06, PZ), Color(0.86, 0.78, 0.58), 13, 0.0031)
	# floor glows
	_floor_glow(Vector3(zx - 1.2, 0, -1.2), Vector2(5.0, 6.0), Color(1.0, 0.76, 0.44, 0.26))
	_floor_glow(Vector3(zx + 2.4, 0, -2.0), Vector2(3.4, 4.2), Color(0.30, 0.86, 0.86, 0.10))
	# ---- theft panel
	_panel(27.25, 3.0, 2.15, 2.55, Color("#5a2030"), Color("#d9a84c"))
	_label("DIEBSTAHL", Vector3(27.25, 3.88, PZ), Color(1.18, 0.96, 0.62), 42, 0.0038, 6, Color("#2a0c12"))
	_label("— THEFT —", Vector3(27.25, 3.52, PZ), Color(0.95, 0.82, 0.62), 24, 0.0032)
	var gold := _mat(Color("#f0c14a"), 0.35, Color("#d9a01e"), 1.1)
	_box(Vector3(0.82, 0.21, 0.06), Vector3(27.08, 2.56, -4.30), gold, false, Vector3(0, 0, 0.03))
	_box(Vector3(0.74, 0.19, 0.06), Vector3(27.16, 2.79, -4.30), gold, false, Vector3(0, 0, -0.05))
	_box(Vector3(0.66, 0.17, 0.06), Vector3(27.06, 3.01, -4.30), gold, false, Vector3(0, 0, 0.04))
	_cyl_p(self, 0.11, 0.11, 0.06, Vector3(27.82, 2.32, -4.30), gold, Vector3(PI * 0.5, 0, 0), false, 16)
	_sphere_p(self, 0.24, Vector3(27.62, 2.05, -4.31), _mat(Color("#8a2a36"), 0.6), Vector3(1.0, 0.92, 0.18), false)
	_label("$", Vector3(27.62, 2.06, -4.26), Color(1.12, 0.95, 0.58), 44, 0.0034, 4, Color("#3a1410"))
	# ---- map panel
	_panel(30.12, 3.02, 3.32, 2.65, Color("#1f4a5a"), Color("#59c6d0"))
	_label("3 LÄNDER", Vector3(30.12, 4.02, PZ), Color(0.86, 0.98, 1.0), 42, 0.0038, 5, Color("#0a2028"))
	var fx := 30.12
	var fy := 3.58
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx - 0.78, fy + 0.13, -4.31), _mat(Color("#18181e"), 0.6), false)
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx - 0.78, fy - 0.01, -4.31), _mat(Color("#c83434"), 0.6), false)
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx - 0.78, fy - 0.15, -4.31), _mat(Color("#e8c04a"), 0.55), false)
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx, fy + 0.13, -4.31), _mat(Color("#c83434"), 0.6), false)
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx, fy - 0.01, -4.31), _mat(Color("#efe9da"), 0.6), false)
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx, fy - 0.15, -4.31), _mat(Color("#c83434"), 0.6), false)
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx + 0.78, fy + 0.13, -4.31), _mat(Color("#3b5aa8"), 0.6), false)
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx + 0.78, fy - 0.01, -4.31), _mat(Color("#efe9da"), 0.6), false)
	_box(Vector3(0.46, 0.14, 0.04), Vector3(fx + 0.78, fy - 0.15, -4.31), _mat(Color("#c83434"), 0.6), false)
	_label("DE", Vector3(fx - 0.78, 3.90, PZ + 0.03), Color(0.82, 0.9, 0.92), 18, 0.0030)
	_label("AT", Vector3(fx, 3.90, PZ + 0.03), Color(0.82, 0.9, 0.92), 18, 0.0030)
	_label("FR", Vector3(fx + 0.78, 3.90, PZ + 0.03), Color(0.82, 0.9, 0.92), 18, 0.0030)
	_label("?", Vector3(30.12, 2.92, PZ + 0.04), Color(1.22, 0.92, 0.48), 116, 0.0042, 7, Color("#2a1a08"))
	_label("40 TATORTE", Vector3(30.12, 2.28, PZ), Color(0.88, 1.0, 1.02), 40, 0.0038, 4, Color("#0a2028"))
	_label("VERBINDUNG GESUCHT", Vector3(30.12, 1.94, PZ), Color(0.60, 0.82, 0.86), 20, 0.0030)
	# pins on map corners
	for pp in [[-1.35, 2.55], [1.35, 2.7], [1.3, 4.28], [-1.35, 4.3]]:
		_sphere_p(self, 0.05, Vector3(30.12 + float(pp[0]), float(pp[1]), -4.28), _mat(Color("#e8c15a"), 0.35, Color("#e8c15a"), 0.8), Vector3.ONE, false)
	# ---- murder panel
	_panel(32.83, 3.0, 2.1, 2.55, Color("#20242e"), Color("#d94848"))
	_label("MORD", Vector3(32.83, 3.84, PZ), Color(1.25, 0.62, 0.58), 58, 0.0038, 6, Color("#2a0c10"))
	_label("— MURDER —", Vector3(32.83, 3.42, PZ), Color(0.92, 0.80, 0.80), 24, 0.0032)
	# chalk body outline drawn on the panel
	var chalk := _mat(Color("#d9d6cc"), 0.6, Color("#b9b6ac"), 0.25)
	_cyl_p(self, 0.16, 0.16, 0.03, Vector3(32.83, 2.82, -4.30), chalk, Vector3(PI * 0.5, 0, 0), false, 16)
	_box(Vector3(0.24, 0.72, 0.03), Vector3(32.83, 2.32, -4.30), chalk, false)
	for sx in [-1.0, 1.0]:
		_box(Vector3(0.08, 0.62, 0.03), Vector3(32.83 + sx * 0.34, 2.45, -4.30), chalk, false, Vector3(0, 0, sx * 0.7))
		_box(Vector3(0.08, 0.62, 0.03), Vector3(32.83 + sx * 0.19, 1.78, -4.30), chalk, false, Vector3(0, 0, sx * 0.22))
	# ---- evidence table + loot
	_counter(27.7, -2.6, 4.0, 1.3, 1.25, Color("#6d523e"), Color("#e6d6b8"))
	var gr := _mat(Color("#f0c14a"), 0.35, Color("#d9a01e"), 0.9)
	_box(Vector3(0.86, 0.22, 0.42), Vector3(26.45, 1.40, -2.55), gr, true, Vector3(0, 0.06, 0))
	_box(Vector3(0.78, 0.20, 0.40), Vector3(26.52, 1.62, -2.55), gr, true, Vector3(0, -0.08, 0))
	_box(Vector3(0.70, 0.18, 0.38), Vector3(26.44, 1.83, -2.55), gr, true, Vector3(0, 0.05, 0))
	_cyl_p(self, 0.20, 0.20, 0.34, Vector3(27.7, 1.44, -2.45), _mat(Color("#e8b83a"), 0.35, Color("#c9921a"), 0.6), Vector3.ZERO, true, 18)
	_cyl_p(self, 0.17, 0.17, 0.28, Vector3(27.7, 1.75, -2.45), _mat(Color("#ffd45e"), 0.35, Color("#dfa822"), 0.7), Vector3.ZERO, true, 18)
	_box(Vector3(0.72, 0.52, 0.44), Vector3(28.55, 1.53, -2.62), _mat(Color("#a83a3e"), 0.75), true, Vector3(0, -0.16, 0))
	_label("$", Vector3(28.55, 1.55, -2.38), Color(1.12, 0.95, 0.58), 48, 0.0034, 4, Color("#3a1410"))
	_cyl_p(self, 0.30, 0.30, 0.05, Vector3(29.2, 1.30, -2.6), gold, Vector3.ZERO, false, 18)
	# ---- center evidence table
	_counter(30.2, -2.9, 3.2, 1.2, 1.15, Color("#8a6a52"), Color("#e8dcc4"))
	_box(Vector3(1.05, 0.36, 0.78), Vector3(29.45, 1.35, -2.9), _mat(Color("#b98c4a"), 0.85), true)
	_box(Vector3(1.0, 0.04, 0.74), Vector3(29.45, 1.55, -2.9), _mat(Color("#e8d8b4"), 0.7), false, Vector3(0, 0.06, 0))
	_box(Vector3(0.92, 0.30, 0.68), Vector3(30.5, 1.32, -2.85), _mat(Color("#a87c44"), 0.85), true, Vector3(0, 0.12, 0))
	_box(Vector3(0.82, 0.055, 0.56), Vector3(30.2, 1.26, -2.62), _mat(Color("#f4efe0"), 0.7), true, Vector3(0, -0.1, 0))
	_cyl_p(self, 0.21, 0.21, 0.10, Vector3(30.85, 1.24, -2.72), _mat(Color("#d8d2c0"), 0.6), Vector3.ZERO, true, 16)
	# chalk outline on the floor in front
	var ch2 := _mat(Color("#e2dece"), 0.7, Color("#9a9688"), 0.12)
	_cyl_p(self, 0.16, 0.16, 0.014, Vector3(32.35, 0.022, -1.25), _mat(Color("#e2dece"), 0.7), Vector3.ZERO, false, 16)
	_box(Vector3(0.24, 0.014, 0.66), Vector3(32.35, 0.022, -1.72), _mat(Color("#e2dece"), 0.7), false)
	for sx in [-1.0, 1.0]:
		_box(Vector3(0.10, 0.014, 0.62), Vector3(32.35 + sx * 0.36, 0.022, -1.55), _mat(Color("#e2dece"), 0.7), false, Vector3(0, sx * 0.65, 0))
	# ---- side furniture
	_cabinet(36.3, -3.9, 1.6, 2.5, 0.9, Color("#8c9aa2"))
	_cabinet(23.7, -3.9, 1.6, 2.1, 0.9, Color("#8c9aa2"))
	_box(Vector3(0.9, 1.2, 0.9), Vector3(23.2, 0.6, -1.4), _mat(Color("#6d4a34"), 0.88), true)
	_box(Vector3(1.1, 0.5, 0.8), Vector3(35.0, 0.25, -1.2), _mat(Color("#8a6a52"), 0.88), true, Vector3(0, 0.2, 0))
	_box(Vector3(0.9, 0.4, 0.7), Vector3(35.1, 0.7, -1.25), _mat(Color("#a07a58"), 0.88), true, Vector3(0, -0.15, 0))
	# ---- ceiling lamps & lights
	_pendant(28.6, 5.75, -0.7, Color("#ffd08a"), 0.30, 1.0)
	_pendant(31.5, 5.75, -0.7, Color("#ffd08a"), 0.30, 1.0)
	_omni(Vector3(29.6, 5.2, -0.4), Color("#ffd49a"), 1.65, 11.0, 1.2)
	_omni(Vector3(30.8, 4.4, -3.0), Color("#ffb86e"), 0.85, 7.5, 1.4)
	# ---- standing EVIDENZ sign at far left
	_cyl_p(self, 0.045, 0.055, 2.4, Vector3(24.2, 1.2, -1.0), _mat(Color("#2a2620"), 0.6), Vector3.ZERO, true, 10)
	_panel(24.2, 2.55, 2.2, 0.56, Color("#2f4a3a"), Color("#c9a24a"), -1.0, 0.035)
	_label("EVIDENZ", Vector3(24.2, 2.55, -0.90), Color(1.08, 1.0, 0.82), 46, 0.0038, 4, Color("#16221a"))
	# wall windows? none (interior room)

# ---------------------------------------------------------------- zone 60: DNA lab
func _build_zone_60() -> void:
	var zx := 60.0
	var PZ := -4.38
	_tile_floor(zx, Color("#bfd8e0"), Color("#7f9fae"), Color("#a6c4cf"), 8, 8, 0.28, 0.8)
	_wall_shell(zx, Color("#dbe6ec"), Color("#9fb7c4"), Color("#5f7c90"))
	# top wall sign
	_panel(zx, 5.28, 5.4, 0.94, Color("#17385a"), Color("#59d6e0"))
	_label("DNA-LABOR", Vector3(zx, 5.40, PZ), Color(0.86, 1.04, 1.18), 64, 0.0040, 6, Color("#0a2230"))
	_label("INSTITUT FÜR FORENSISCHE GENETIK", Vector3(zx, 5.00, PZ), Color(0.66, 0.84, 0.94), 23, 0.0031)
	# floor glows
	_floor_glow(Vector3(60.2, 0, -1.4), Vector2(6.0, 6.4), Color(0.46, 0.86, 1.0, 0.24))
	_floor_glow(Vector3(59.5, 0, -2.4), Vector2(4.0, 3.0), Color(1.0, 0.46, 0.72, 0.14))
	_floor_glow(Vector3(61.4, 0, -2.0), Vector2(3.0, 3.4), Color(0.34, 0.96, 0.88, 0.16))
	# ---- big DNA double helix panel
	_panel(60.2, 3.15, 3.8, 2.66, Color("#0b1e33"), Color("#39d6e6"))
	_helix_deco(60.2, 3.52, 1.36, -4.34, Color("#6ff4ff"), Color("#ff7ad0"), 0.72, 1.5, 12)
	_label("DNA-DOPPELHELIX", Vector3(60.2, 2.62, PZ), Color(0.78, 0.98, 1.06), 36, 0.0036, 4, Color("#061622"))
	_label("MATCH 100%", Vector3(60.2, 2.15, PZ), Color(0.72, 1.22, 1.28), 52, 0.0039, 6, Color("#062028"))
	_halo_fx(Vector3(60.2, 3.4, -4.28), Vector2(3.6, 3.0), Color("#39d6e6"), 0.22, "pulse", 2.0, 0.3)
	# helix sparkles
	for sx in [[-1.55, 4.3], [1.5, 4.22], [-1.65, 2.0], [1.62, 2.08], [0.95, 3.9], [-0.9, 3.1], [1.2, 2.9], [-1.1, 4.0]]:
		var hc := Color("#6ff4ff") if int(absf(float(sx[0])) * 10.0) % 2 == 0 else Color("#ff7ad0")
		_halo_fx(Vector3(60.2 + float(sx[0]), float(sx[1]), -4.22), Vector2(0.5, 0.5), hc, 0.55, "blink", 2.2 + absf(float(sx[1])) * 0.4, float(sx[0]))
	# ---- FEHLER? glitch overlay (t 12.55 - 20)
	var ov_l1 := _label_node("FEHLER?", Vector3(60.2, 3.62, -4.12), Color(1.55, 0.34, 0.30), 124, 0.0042, 10, Color("#2a0608"))
	add_child(ov_l1)
	var ov_l2 := _label_node("KEIN TREFFER", Vector3(60.2, 3.02, -4.12), Color(1.42, 0.86, 0.52), 34, 0.0034, 5, Color("#2a1206"))
	add_child(ov_l2)
	var ov_gm := _halo_fx(Vector3(60.2, 3.5, -4.24), Vector2(4.2, 1.8), Color("#ff3a2e"), 0.42, "static", 0.0, 0.0)
	var ov_bar1 := _box(Vector3(3.2, 0.08, 0.03), Vector3(60.2, 4.14, -4.16), _mat(Color("#ff3a2e"), 0.4, Color("#ff3a2e"), 1.0), false)
	var ov_bar2 := _box(Vector3(2.6, 0.08, 0.03), Vector3(60.4, 2.78, -4.16), _mat(Color("#ff3a2e"), 0.4, Color("#ff3a2e"), 1.0), false)
	var ov_items: Array = [{"l": ov_l1, "la": 1.0}, {"l": ov_l2, "la": 0.95}, {"m": ov_gm, "b": 0.42}, {"n": ov_bar1}, {"n": ov_bar2}]
	ov_l1.visible = false
	ov_l2.visible = false
	ov_bar1.visible = false
	ov_bar2.visible = false
	fx_vis.append({"items": ov_items, "t0": 12.55, "t1": 20.0, "speed": 7.5, "phase": 0.0})
	# ---- bench + equipment
	_counter(59.6, -2.9, 6.4, 1.3, 1.3, Color("#9fb3bd"), Color("#eef6f8"))
	var top_y := 1.30
	# vial tray + colour vials with glow
	_box(Vector3(1.6, 0.12, 0.6), Vector3(58.6, top_y + 0.06, -2.88), _mat(Color("#b9d2dc"), 0.6), true)
	var vials := [[58.05, Color("#39c7d8"), 0.5], [58.45, Color("#ff5f9e"), 0.56], [58.85, Color("#ffd36a"), 0.46], [59.25, Color("#7fb8ff"), 0.52]]
	for v in vials:
		var vc: Color = v[1]
		var vh: float = float(v[2])
		_cyl_p(self, 0.085, 0.085, vh, Vector3(float(v[0]), top_y + 0.12 + vh * 0.5, -2.88), _mat(vc, 0.3, vc, 1.1), Vector3.ZERO, true, 12)
		_sphere_p(self, 0.088, Vector3(float(v[0]), top_y + 0.12 + vh, -2.88), _mat(vc, 0.3, vc, 1.4), Vector3(1.0, 0.5, 1.0), true)
		_halo_fx(Vector3(float(v[0]), top_y + 0.12 + vh + 0.06, -2.82), Vector2(0.5, 0.5), vc, 0.34, "pulse", 1.8, float(v[0]))
	# microscope
	var mt := _mat(Color("#3a4a5e"), 0.55, Color(0, 0, 0), 0.0, 0.25, 0.6)
	_box(Vector3(0.66, 0.14, 0.56), Vector3(58.75, top_y + 0.07, -2.28), mt, true)
	_box(Vector3(0.18, 0.78, 0.20), Vector3(58.96, top_y + 0.48, -2.34), mt, true)
	_cyl_p(self, 0.09, 0.10, 0.54, Vector3(58.94, top_y + 0.92, -2.52), mt, Vector3(-1.15, 0, 0), false, 14)
	_cyl_p(self, 0.11, 0.11, 0.05, Vector3(58.74, top_y + 0.52, -2.24), _mat(Color("#8fd6e6"), 0.3, Color("#5fd0e6"), 0.8), Vector3.ZERO, false, 14)
	_halo_fx(Vector3(58.74, top_y + 0.52, -2.16), Vector2(0.55, 0.55), Color("#6fe0ff"), 0.30, "pulse", 2.4, 0.6)
	# analyzer terminal with readout
	_box(Vector3(1.7, 0.95, 0.55), Vector3(61.1, top_y + 0.475, -2.95), _mat(Color("#2c3e55"), 0.55, Color(0, 0, 0), 0.0, 0.2, 0.6), true)
	_box(Vector3(1.42, 0.76, 0.05), Vector3(61.1, top_y + 0.56, -2.66), _mat(Color("#39d6c6"), 0.35, Color("#1f9a92"), 0.75), false)
	_label("DNA\n100%", Vector3(61.1, top_y + 0.56, -2.62), Color(0.72, 1.18, 1.16), 39, 0.0038, 4, Color("#062026"))
	_halo_fx(Vector3(61.1, top_y + 0.56, -2.58), Vector2(2.2, 1.6), Color("#39d6c6"), 0.26, "pulse", 2.6, 1.1)
	_box(Vector3(1.36, 0.08, 0.5), Vector3(61.1, top_y + 0.04, -2.30), _mat(Color("#dfe4e8"), 0.6), false)
	# centrifuge
	_cyl_p(self, 0.46, 0.50, 0.72, Vector3(62.6, top_y + 0.36, -2.85), _mat(Color("#d9e3e8"), 0.45), Vector3.ZERO, true, 24)
	_cyl_p(self, 0.40, 0.36, 0.30, Vector3(62.6, top_y + 0.86, -2.85), _mat(Color("#b7c9d1"), 0.4), Vector3.ZERO, true, 24)
	_cyl_p(self, 0.10, 0.10, 0.06, Vector3(62.6, top_y + 1.03, -2.85), _mat(Color("#39d6c6"), 0.3, Color("#39d6c6"), 1.4), Vector3.ZERO, false, 12)
	# racks right
	_box(Vector3(1.3, 0.12, 0.7), Vector3(64.0, top_y + 0.06, -2.75), _mat(Color("#a7bfca"), 0.6), true)
	for rx in [63.65, 63.98, 64.31]:
		var rc := Color("#39c7d8") if rx < 63.8 else (Color("#ff5f9e") if rx < 64.1 else Color("#ffd36a"))
		_cyl_p(self, 0.075, 0.075, 0.46, Vector3(rx, top_y + 0.35, -2.75), _mat(rc, 0.3, rc, 1.0), Vector3.ZERO, true, 12)
		_halo_fx(Vector3(rx, top_y + 0.64, -2.70), Vector2(0.46, 0.46), rc, 0.32, "pulse", 2.0, rx)
	# ---- side furniture
	_cabinet(65.4, -3.9, 1.6, 2.5, 0.9, Color("#9fb8c4"))
	_cabinet(54.6, -3.9, 1.6, 2.5, 0.9, Color("#9fb8c4"))
	# cooling unit with light on left
	_box(Vector3(0.8, 2.0, 0.8), Vector3(55.9, 1.0, -2.4), _mat(Color("#dbe8ee"), 0.5), true)
	_box(Vector3(0.66, 0.55, 0.04), Vector3(55.9, 1.55, -1.99), _mat(Color("#8fd6e6"), 0.3, Color("#5fc6e0"), 0.55), false)
	# ---- overhead lights
	_box(Vector3(3.8, 0.10, 0.42), Vector3(60.2, 6.35, -1.8), _mat(Color("#d8f2fa"), 0.4, Color("#c8eeff"), 1.4), false)
	_halo_fx(Vector3(60.2, 6.25, -1.7), Vector2(4.4, 1.4), Color("#bfeaff"), 0.20, "pulse", 1.2, 0.2)
	_omni(Vector3(60.2, 5.2, -0.2), Color("#d6f2ff"), 1.55, 11.5, 1.2)
	_omni(Vector3(60.6, 2.7, -2.0), Color("#62e0f0"), 0.85, 7.0, 1.4)

# ---------------------------------------------------------------- zone 90: Phantom HQ (press / war room)
func _build_zone_90() -> void:
	var zx := 90.0
	var PZ := -4.38
	_tile_floor(zx, Color("#564250"), Color("#332634"), Color("#463542"), 8, 8, 0.42, 0.6)
	_wall_shell(zx, Color("#3c3348"), Color("#2a2334"), Color("#1a1624"))
	# top wall sign
	_panel(zx, 6.22, 6.2, 1.04, Color("#15121c"), Color("#ff6a6a"))
	_label("PHANTOM HQ", Vector3(zx, 6.34, PZ), Color(1.42, 0.58, 0.54), 68, 0.0040, 8, Color("#2a080c"))
	_label("PRESSE · BEWEISE · BELOHNUNG", Vector3(zx, 5.90, PZ), Color(0.72, 0.62, 0.68), 23, 0.0031)
	# floor glows
	_floor_glow(Vector3(90.2, 0, -1.2), Vector2(6.6, 6.2), Color(1.0, 0.62, 0.36, 0.24))
	_floor_glow(Vector3(93.5, 0, -1.6), Vector2(4.0, 4.6), Color(1.0, 0.74, 0.36, 0.26))
	_floor_glow(Vector3(92.6, 0, -1.2), Vector2(3.6, 5.0), Color(1.0, 0.24, 0.20, 0.12))
	_floor_glow(Vector3(88.0, 0, -1.2), Vector2(3.4, 4.6), Color(0.24, 0.46, 1.0, 0.12))
	# ---- wanted poster
	_panel(90.15, 3.42, 3.3, 4.03, Color("#0e121d"), Color("#d9a84c"))
	_label("GESUCHT", Vector3(90.15, 5.08, PZ), Color(1.20, 0.96, 0.54), 58, 0.0040, 6, Color("#2a1c08"))
	_label("DER PHANTOM", Vector3(90.15, 4.64, PZ), Color(0.96, 0.90, 0.78), 36, 0.0036, 4, Color("#12101a"))
	# silhouette
	_disc(90.15, 3.42, -4.31, 0.72, Color("#16223a"))
	_sphere_p(self, 0.28, Vector3(90.15, 3.88, -4.28), _mat(Color("#070c16"), 0.8), Vector3(1.0, 1.0, 0.12), false)
	_box(Vector3(0.86, 0.78, 0.04), Vector3(90.15, 3.10, -4.29), _mat(Color("#070c16"), 0.8), false)
	_box(Vector3(0.40, 0.90, 0.035), Vector3(89.72, 2.96, -4.30), _mat(Color("#070c16"), 0.8), false, Vector3(0, 0, 0.34))
	_label("?", Vector3(90.72, 3.95, -4.27), Color(1.22, 0.94, 0.46), 104, 0.0042, 6, Color("#1c1406"))
	_label("40 TATORTE", Vector3(90.15, 2.30, PZ), Color(1.10, 0.92, 0.62), 42, 0.0038, 4, Color("#20180c"))
	_label("SEIT 1993 · UNBEKANNT", Vector3(90.15, 1.90, PZ), Color(0.66, 0.74, 0.84), 24, 0.0031)
	_halo_fx(Vector3(90.15, 3.4, -4.26), Vector2(3.0, 3.2), Color("#4a8cff"), 0.12, "pulse", 1.6, 0.4)
	# ---- reward board
	_panel(93.45, 3.45, 2.8, 1.8, Color("#7a1e24"), Color("#e8c15a"))
	_label("BELOHNUNG", Vector3(93.45, 3.96, PZ), Color(1.18, 0.96, 0.58), 46, 0.0038, 5, Color("#2a1008"))
	_label("€ 300.000", Vector3(93.45, 3.46, PZ), Color(1.16, 1.06, 0.82), 62, 0.0040, 6, Color("#2a1408"))
	_label("FÜR HINWEISE ZUR ERMITTLUNG", Vector3(93.45, 2.96, PZ), Color(0.92, 0.80, 0.60), 20, 0.0030)
	_halo_fx(Vector3(93.45, 3.45, -4.26), Vector2(3.3, 2.3), Color("#ffcf5a"), 0.28, "pulse", 2.1, 0.8)
	# ---- newspaper front page
	_panel(87.35, 3.1, 2.35, 2.98, Color("#e9dfc4"), Color("#2a2428"))
	_label("PHANTOM JAGT", Vector3(87.35, 4.10, PZ), Color(0.12, 0.11, 0.13), 38, 0.0036, 0, Color("#e9dfc4"))
	_box(Vector3(1.98, 0.035, 0.02), Vector3(87.35, 3.86, -4.30), _mat(Color("#2a2428"), 0.7), false)
	_label("DNA-SPUR!", Vector3(87.35, 3.56, PZ), Color(0.74, 0.14, 0.14), 52, 0.0039, 0, Color("#e9dfc4"))
	for li in range(4):
		_box(Vector3(1.9 - float(li % 2) * 0.35, 0.045, 0.02), Vector3(87.35, 3.08 - float(li) * 0.15, -4.30), _mat(Color("#7a7264"), 0.8), false)
	_box(Vector3(1.9, 0.95, 0.04), Vector3(87.35, 1.92, -4.31), _mat(Color("#2a2a36"), 0.8), false)
	_box(Vector3(1.3, 0.08, 0.03), Vector3(87.35, 2.35, -4.28), _mat(Color("#46506a"), 0.8), false)
	_sphere_p(self, 0.20, Vector3(87.35, 2.12, -4.28), _mat(Color("#10141e"), 0.8), Vector3(1.0, 1.0, 0.12), false)
	_box(Vector3(0.7, 0.42, 0.03), Vector3(87.35, 1.70, -4.28), _mat(Color("#10141e"), 0.8), false)
	# ---- press desks
	_counter(90.2, -2.7, 7.2, 1.5, 1.2, Color("#59414e"), Color("#e8d8c0"))
	var ty := 1.20
	# file stacks
	for fs in [[87.7, -2.6, 0.0], [89.0, -2.55, 0.1], [91.25, -2.6, -0.08]]:
		var fxc: float = float(fs[0])
		var fzc: float = float(fs[1])
		_box(Vector3(1.0, 0.15, 0.72), Vector3(fxc, ty + 0.075, fzc), _mat(Color("#efe7d2"), 0.75), true, Vector3(0, float(fs[2]), 0))
		_box(Vector3(0.94, 0.13, 0.68), Vector3(fxc + 0.04, ty + 0.21, fzc - 0.02), _mat(Color("#e3d8be"), 0.75), true, Vector3(0, float(fs[2]) * 1.5, 0))
		_box(Vector3(0.90, 0.13, 0.64), Vector3(fxc - 0.03, ty + 0.34, fzc), _mat(Color("#f2ecdc"), 0.75), true, Vector3(0, -float(fs[2]) * 1.2, 0))
	# radio / recorder + mic
	_box(Vector3(0.58, 0.42, 0.42), Vector3(90.2, ty + 0.21, -2.55), _mat(Color("#5a3a3a"), 0.7), true)
	_cyl_p(self, 0.11, 0.11, 0.2, Vector3(90.2, ty + 0.52, -2.42), _mat(Color("#c0c8cc"), 0.35), Vector3.ZERO, false, 14)
	_sphere_p(self, 0.13, Vector3(90.2, ty + 0.68, -2.42), _mat(Color("#aab2b8"), 0.35), Vector3(1.0, 1.1, 1.0), false)
	_label("PRESSE", Vector3(90.2, ty + 0.22, -2.33), Color(0.92, 0.86, 0.74), 17, 0.0030)
	# second desk
	_counter(94.2, -2.5, 3.2, 1.3, 1.25, Color("#4f3a45"), Color("#e8d8c0"))
	_box(Vector3(0.95, 0.16, 0.7), Vector3(94.6, 1.40, -2.5), _mat(Color("#efe7d2"), 0.75), true, Vector3(0, 0.1, 0))
	_box(Vector3(0.9, 0.14, 0.66), Vector3(94.63, 1.55, -2.52), _mat(Color("#e3d8be"), 0.75), true, Vector3(0, -0.05, 0))
	# banker desk lamp
	var lamp_m := _mat(Color("#2f6a4e"), 0.5, Color("#2f6a4e"), 0.6)
	_cyl_p(self, 0.16, 0.18, 0.05, Vector3(95.2, 1.30, -2.45), _mat(Color("#c9a24a"), 0.35, Color("#c9a24a"), 0.5), Vector3.ZERO, false, 16)
	_cyl_p(self, 0.03, 0.03, 0.5, Vector3(95.2, 1.57, -2.45), _mat(Color("#c9a24a"), 0.35, Color("#c9a24a"), 0.5), Vector3.ZERO, false, 10)
	_box(Vector3(0.46, 0.16, 0.26), Vector3(95.2, 1.86, -2.45), lamp_m, false)
	_box(Vector3(0.38, 0.04, 0.22), Vector3(95.2, 1.78, -2.45), _mat(Color("#ffe2a0"), 0.3, Color("#ffe2a0"), 2.6), false)
	_halo_fx(Vector3(95.2, 1.78, -2.34), Vector2(1.5, 1.2), Color("#ffd890"), 0.34, "pulse", 1.8, 0.5)
	_omni(Vector3(95.0, 1.9, -2.1), Color("#ffd18a"), 0.85, 5.5, 1.5)
	# ---- crates
	for cr in [[86.4, -1.4, 1.3, 1.0], [94.4, -0.8, 1.3, 1.1]]:
		var cxc: float = float(cr[0])
		var czc: float = float(cr[1])
		var cwc: float = float(cr[2])
		var chc: float = float(cr[3])
		_box(Vector3(cwc, chc, 1.0), Vector3(cxc, chc * 0.5, czc), _mat(Color("#8a6a52"), 0.88), true)
		_box(Vector3(cwc * 0.82, chc * 0.8, 0.9), Vector3(cxc + 0.1, chc + chc * 0.42, czc - 0.05), _mat(Color("#a07a58"), 0.88), true, Vector3(0, 0.22, 0))
		_box(Vector3(cwc, 0.07, 1.04), Vector3(cxc, chc * 0.66, czc), _mat(Color("#6d523e"), 0.85), false)
	# ---- press cameras with flashing bulbs
	_press_camera(87.2, 2.0, 0.0)
	_press_camera(93.0, 2.2, 1.7)
	# ---- police beacons (blue left, red right)
	_beacon(88.0, 4.6, -1.6, Color("#4f8dff"), 0.0)
	_beacon(92.6, 4.6, -1.6, Color("#ff5a4a"), 1.7)
	# ---- GESUCHT standing sign far left
	_cyl_p(self, 0.045, 0.055, 2.5, Vector3(85.2, 1.25, -0.8), _mat(Color("#241f28"), 0.6), Vector3.ZERO, true, 10)
	_panel(85.2, 2.72, 2.2, 0.58, Color("#b13b30"), Color("#e8c15a"), -0.8, 0.035)
	_label("GESUCHT", Vector3(85.2, 2.72, -0.70), Color(1.12, 1.02, 0.82), 46, 0.0038, 4, Color("#2a100c"))
	# ---- room lighting
	_omni(Vector3(90.2, 5.0, -0.3), Color("#ffd2a0"), 1.35, 11.5, 1.25)
	_omni(Vector3(93.6, 4.6, -1.8), Color("#ffc27a"), 0.95, 8.0, 1.4)

# ---------------------------------------------------------------- zone 120: CCTV control room
func _build_zone_120() -> void:
	var zx := 120.0
	var PZ := -4.38
	_tile_floor(zx, Color("#28344c"), Color("#101826"), Color("#1f2a40"), 8, 8, 0.36, 0.7)
	_wall_shell(zx, Color("#1f2b40"), Color("#162033"), Color("#0e1626"))
	_panel(zx, 5.95, 3.3, 0.94, Color("#0c1626"), Color("#6ff0e6"))
	_label("CCTV", Vector3(zx, 6.07, PZ), Color(0.62, 1.28, 1.26), 64, 0.0040, 6, Color("#06242a"))
	_label("ÜBERWACHUNG · 24 KAMERAS · ZEITSCHRON", Vector3(zx, 5.67, PZ), Color(0.54, 0.80, 0.86), 22, 0.0031)
	_floor_glow(Vector3(118.9, 0, -1.4), Vector2(6.6, 6.2), Color(0.30, 0.78, 1.0, 0.22))
	_floor_glow(Vector3(117.8, 0, -2.0), Vector2(3.6, 3.4), Color(1.0, 0.72, 0.40, 0.22))
	_floor_glow(Vector3(121.4, 0, -1.8), Vector2(3.4, 3.8), Color(0.34, 0.62, 1.0, 0.16))
	# ---- 4 x 2 screen wall
	_panel(118.6, 3.25, 6.2, 3.1, Color("#0a1220"), Color("#3a5068"), -4.53, 0.045)
	var sw := 1.38
	var sh := 1.32
	var x_start := 118.6 - (4.0 * sw + 3.0 * 0.12) * 0.5 + sw * 0.5
	for i in range(8):
		var col: int = i % 4
		var row_top: bool = i < 4
		var sx: float = x_start + float(col) * (sw + 0.12)
		var sy: float = 3.97 if row_top else 2.53
		var num: int = i + 1
		var scr_col := Color("#0f2036")
		var has_feed := true
		if num == 2 or num == 5:
			scr_col = Color("#1a1420")
			has_feed = false
		elif num == 4:
			scr_col = Color("#2a1020")
		_box(Vector3(sw, sh, 0.04), Vector3(sx, sy, -4.41), _mat(scr_col, 0.4, scr_col.lightened(0.1), 0.35), false)
		_box(Vector3(sw - 0.08, sh - 0.08, 0.02), Vector3(sx, sy, -4.39), _mat(Color("#050a12"), 0.6), false)
		if has_feed and num != 4:
			# fake CCTV feed: scan bars + floor line
			for bi in range(4):
				var bw: float = 0.42 + 0.5 * absf(sin(float(num) * 1.7 + float(bi) * 1.3))
				_box(Vector3(bw, 0.05, 0.015), Vector3(sx - 0.58 + bw * 0.5, sy + 0.34 - float(bi) * 0.17, -4.37), _mat(Color("#1f4a62"), 0.4, Color("#1c4f68"), 0.6), false)
			_box(Vector3(sw - 0.16, 0.03, 0.015), Vector3(sx, sy - 0.30, -4.37), _mat(Color("#2a6378"), 0.4, Color("#2a7088"), 0.6), false)
			_label("CAM %02d" % num, Vector3(sx - 0.42, sy + 0.52, -4.36), Color(0.62, 1.05, 0.98), 21, 0.0028, 3, Color("#04141a"))
			if num == 3 or num == 7 or num == 8:
				_sphere_p(self, 0.035, Vector3(sx + 0.52, sy + 0.54, -4.36), _mat(Color("#ff4a4a"), 0.3, Color("#ff4a4a"), 2.4), Vector3.ONE, false)
				_halo_fx(Vector3(sx + 0.52, sy + 0.54, -4.34), Vector2(0.30, 0.30), Color("#ff4a4a"), 0.6, "blink", 1.8 + float(num) * 0.11, float(num))
		elif num == 4:
			_label("?", Vector3(sx, sy + 0.08, -4.36), Color(0.56, 1.36, 1.46), 112, 0.0042, 7, Color("#051218"))
			_label("KEIN GESICHT", Vector3(sx, sy - 0.46, -4.36), Color(0.62, 1.05, 1.12), 21, 0.0028, 3, Color("#051218"))
			_halo_fx(Vector3(sx, sy, -4.34), Vector2(2.0, 1.8), Color("#39d6f0"), 0.20, "flicker", 8.4, 0.2)
			_label("CAM 04", Vector3(sx - 0.42, sy + 0.52, -4.36), Color(0.60, 1.02, 1.08), 21, 0.0028, 3, Color("#04141a"))
		else:
			_label("NO SIGNAL", Vector3(sx, sy + 0.06, -4.36), Color(1.28, 0.42, 0.38), 30, 0.0032, 4, Color("#200608"))
			_label("CAM %02d" % num, Vector3(sx - 0.42, sy + 0.52, -4.36), Color(0.82, 0.62, 0.66), 21, 0.0028, 3, Color("#04141a"))
			_halo_fx(Vector3(sx, sy, -4.34), Vector2(2.0, 1.8), Color("#ff4a4a"), 0.18, "flicker", 12.7, float(num) * 0.7)
	_halo_fx(Vector3(118.6, 3.25, -4.24), Vector2(6.8, 4.2), Color("#39d6f0"), 0.15, "flicker", 11.3, 0.4)
	# ---- wall clock
	var clx := 123.55
	var cly := 3.75
	_disc(clx, cly, -4.56, 1.36, Color("#0c1424"))
	_disc(clx, cly, -4.53, 1.28, Color("#d9b45a"), Color("#a8842e"), 0.25)
	_disc(clx, cly, -4.49, 1.18, Color("#ece6d2"))
	for k in range(12):
		var ang: float = float(k) / 12.0 * TAU
		var tx: float = clx + sin(ang) * 0.97
		var ty: float = cly + cos(ang) * 0.97
		var tick_w: float = 0.045 if k % 3 != 0 else 0.075
		_box(Vector3(tick_w, 0.13, 0.025), Vector3(tx, ty, -4.45), _mat(Color("#2e2a2a"), 0.6), false, Vector3(0, 0, -ang))
	_label("ZEIT", Vector3(clx, cly - 0.52, -4.42), Color("#5a4632"), 30, 0.0032)
	var hmin := Node3D.new()
	hmin.position = Vector3(clx, cly, -4.42)
	add_child(hmin)
	_box_p(hmin, Vector3(0.055, 0.92, 0.03), Vector3(0, 0.40, 0), _mat(Color("#221e24"), 0.5), false)
	var hhour := Node3D.new()
	hhour.position = Vector3(clx, cly, -4.40)
	add_child(hhour)
	_box_p(hhour, Vector3(0.075, 0.62, 0.03), Vector3(0, 0.25, 0), _mat(Color("#221e24"), 0.5), false)
	_disc(clx, cly, -4.37, 0.10, Color("#d9b45a"), Color("#d9b45a"), 0.4, 16)
	fx_hands.append([hmin, "min", 2.2, 0.0])
	fx_hands.append([hhour, "hour", 0.18, 1.1])
	_halo_fx(Vector3(clx, cly, -4.32), Vector2(2.6, 2.6), Color("#ffdc9a"), 0.12, "pulse", 1.5, 0.6)
	# ---- consoles
	_counter(120.2, -2.9, 7.4, 1.4, 1.25, Color("#2f3c54"), Color("#8fa3b8"))
	_counter(124.2, -2.5, 2.8, 1.2, 1.2, Color("#2a364c"), Color("#8fa3b8"))
	var ty := 1.27
	# mugs
	var mugs := [[117.6, -2.75, Color("#f0e6d2")], [118.15, -2.9, Color("#e0b48a")], [118.65, -2.62, Color("#f0e6d2")], [119.1, -2.5, Color("#c9d6e0")]]
	for mg in mugs:
		var mc: Color = mg[2]
		_cyl_p(self, 0.13, 0.11, 0.30, Vector3(float(mg[0]), ty + 0.15, float(mg[1])), _mat(mc, 0.45), Vector3.ZERO, true, 16)
		_cyl_p(self, 0.10, 0.10, 0.02, Vector3(float(mg[0]), ty + 0.30, float(mg[1])), _mat(Color("#2a1e1a"), 0.5), Vector3.ZERO, false, 16)
	# file stacks + keyboards
	for fs in [[121.4, -2.85, 1.0, 0.5, 0.7, 0.0], [122.2, -2.9, 0.94, 0.44, 0.66, 0.1]]:
		_box(Vector3(float(fs[2]), float(fs[3]), float(fs[4])), Vector3(float(fs[0]), ty + float(fs[3]) * 0.5, float(fs[1])), _mat(Color("#d8c9a8"), 0.8), true, Vector3(0, float(fs[5]), 0))
	_box(Vector3(1.2, 0.06, 0.52), Vector3(120.6, ty + 0.03, -2.5), _mat(Color("#e6e0d2"), 0.65), true)
	for kr in range(4):
		_box(Vector3(1.02, 0.02, 0.06), Vector3(120.6, ty + 0.065, -2.66 + float(kr) * 0.11), _mat(Color("#9fa8b4"), 0.6), false)
	_box(Vector3(0.9, 0.055, 0.48), Vector3(122.9, ty + 0.03, -2.55), _mat(Color("#dcd6c8"), 0.65), true, Vector3(0, -0.07, 0))
	for kr in range(4):
		_box(Vector3(0.76, 0.02, 0.055), Vector3(122.9, ty + 0.065, -2.70 + float(kr) * 0.10), _mat(Color("#9fa8b4"), 0.6), false)
	# console status LEDs
	var cmd_cols := [Color("#6ff4ff"), Color("#7fff9a"), Color("#ffd36a"), Color("#ff7a9a")]
	for ci in range(6):
		var lx: float = 118.3 + float(ci) * 0.42
		_halo_fx(Vector3(lx, 1.06, -2.18), Vector2(0.30, 0.30), cmd_cols[ci % 4], 0.55, "blink", 1.4 + float(ci % 3) * 0.5, float(ci) * 0.37)
	# warm desk lamp on the console
	_cyl_p(self, 0.15, 0.17, 0.05, Vector3(118.4, ty + 0.025, -2.6), _mat(Color("#c9a24a"), 0.35, Color("#c9a24a"), 0.4), Vector3.ZERO, false, 16)
	_cyl_p(self, 0.028, 0.028, 0.62, Vector3(118.4, ty + 0.34, -2.6), _mat(Color("#c9a24a"), 0.35, Color("#c9a24a"), 0.4), Vector3.ZERO, false, 10)
	_box(Vector3(0.36, 0.16, 0.32), Vector3(118.4, ty + 0.68, -2.6), _mat(Color("#2f6a4e"), 0.5, Color("#2f6a4e"), 0.5), false, Vector3(0, 0, 0.0))
	_box(Vector3(0.28, 0.04, 0.26), Vector3(118.4, ty + 0.59, -2.6), _mat(Color("#ffe2a0"), 0.3, Color("#ffe2a0"), 2.8), false)
	_halo_fx(Vector3(118.4, 2.1, -2.5), Vector2(2.4, 2.0), Color("#ffd890"), 0.34, "pulse", 1.8, 0.2)
	_omni(Vector3(118.4, 2.0, -2.1), Color("#ffd18a"), 1.25, 8.5, 1.5)
	# ---- server racks with blinking LEDs
	_cabinet(114.4, -3.6, 1.6, 2.8, 0.9, Color("#17233a"))
	_cabinet(125.4, -3.6, 1.6, 2.8, 0.9, Color("#17233a"))
	var led_cols := [Color("#6ff4ff"), Color("#7fff9a"), Color("#ffd36a"), Color("#ff7ad0"), Color("#ff5a4a")]
	for r in range(6):
		for c in range(2):
			var ly: float = 1.15 + float(r) * 0.31
			var lc1: Color = led_cols[(r * 2 + c) % 5]
			var lc2: Color = led_cols[(r * 2 + c + 2) % 5]
			var sp1: float = 1.2 + float((r * 3 + c * 5) % 7) * 0.35
			_led(114.05 + float(c) * 0.7, ly, -3.13, lc1, sp1, float(r) * 0.37 + float(c) * 0.9)
			_led(125.05 + float(c) * 0.7, ly, -3.13, lc2, sp1 + 0.25, float(r) * 0.53 + float(c) * 0.7 + 0.3)
	# cable tray + ceiling
	_box(Vector3(15.4, 0.16, 0.5), Vector3(120.0, 6.35, -2.1), _mat(Color("#0c1320"), 0.7), false)
	for hx in [113.2, 116.4, 119.6, 122.8, 126.4]:
		_box(Vector3(0.06, 2.05, 0.06), Vector3(hx, 7.36, -2.1), _mat(Color("#0c1320"), 0.7), false)
	_box(Vector3(15.4, 0.10, 0.10), Vector3(120.0, 6.28, -2.1), _mat(Color("#3a5a7a"), 0.5, Color("#2a6a8a"), 0.5), false)
	_omni(Vector3(120.2, 5.0, -0.2), Color("#8fb4ff"), 1.1, 11.5, 1.25)
	_omni(Vector3(119.2, 3.5, -2.6), Color("#4fd6f0"), 0.8, 7.5, 1.4)

# ---------------------------------------------------------------- zone 150: asylum office
func _build_zone_150() -> void:
	var zx := 150.0
	var PZ := -4.38
	_tile_floor(zx, Color("#b8ad8f"), Color("#6f6548"), Color("#a39878"), 8, 8, 0.45, 0.5)
	_wall_shell(zx, Color("#d7cfb8"), Color("#8a8a6e"), Color("#4f513e"))
	_panel(zx, 5.35, 5.8, 0.94, Color("#353b55"), Color("#c9a24a"))
	_label("ASYLBEHÖRDE", Vector3(zx, 5.47, PZ), Color(1.06, 1.0, 0.84), 62, 0.0040, 6, Color("#161a28"))
	_label("AMT FÜR MIGRATION · FORMULAR 14-B", Vector3(zx, 5.07, PZ), Color(0.86, 0.80, 0.60), 23, 0.0031)
	_floor_glow(Vector3(150.0, 0, -1.3), Vector2(6.2, 6.2), Color(1.0, 0.78, 0.46, 0.24))
	_floor_glow(Vector3(151.8, 0, -1.5), Vector2(3.4, 4.0), Color(1.0, 0.30, 0.26, 0.16))
	# ---- ASYLANT form panel
	_panel(148.9, 3.1, 2.55, 3.03, Color("#efe6cf"), Color("#8a7654"))
	_label("ASYLANT", Vector3(148.9, 4.22, PZ), Color(0.14, 0.12, 0.12), 52, 0.0040)
	_label("ANTRAG · FORMULAR 14-B", Vector3(148.9, 3.86, PZ), Color(0.30, 0.25, 0.20), 22, 0.0031)
	_box(Vector3(0.84, 1.06, 0.035), Vector3(148.20, 3.02, -4.31), _mat(Color("#3a3a46"), 0.7), false)
	_box(Vector3(0.70, 0.92, 0.03), Vector3(148.20, 3.02, -4.28), _mat(Color("#b9b4a4"), 0.75), false)
	_sphere_p(self, 0.15, Vector3(148.20, 3.20, -4.25), _mat(Color("#5f6070"), 0.75), Vector3(1.0, 1.05, 0.14), false)
	_box(Vector3(0.46, 0.30, 0.03), Vector3(148.20, 2.90, -4.26), _mat(Color("#5f6070"), 0.75), false)
	_label("FOTO", Vector3(148.20, 2.47, -4.26), Color(0.30, 0.26, 0.20), 16, 0.0028)
	# text bars right column
	var bar_m := _mat(Color("#6a6252"), 0.8)
	var bar_ws := [0.90, 0.76, 0.86, 0.66, 0.80]
	for bi in range(5):
		_box(Vector3(float(bar_ws[bi]), 0.045, 0.02), Vector3(149.38, 3.50 - float(bi) * 0.17, -4.30), bar_m, false)
	# fingerprint whorl
	var fp_y := 2.16
	var fp_x := 148.36
	_disc(fp_x, fp_y, -4.34, 0.235, Color("#4a3f36"), Color(0, 0, 0), 0.0, 22)
	_disc(fp_x, fp_y, -4.335, 0.198, Color("#efe6cf"), Color(0, 0, 0), 0.0, 22)
	_disc(fp_x, fp_y, -4.33, 0.162, Color("#4a3f36"), Color(0, 0, 0), 0.0, 22)
	_disc(fp_x, fp_y, -4.325, 0.126, Color("#efe6cf"), Color(0, 0, 0), 0.0, 22)
	_disc(fp_x, fp_y, -4.32, 0.092, Color("#4a3f36"), Color(0, 0, 0), 0.0, 22)
	_disc(fp_x, fp_y, -4.315, 0.058, Color("#efe6cf"), Color(0, 0, 0), 0.0, 22)
	_disc(fp_x, fp_y, -4.31, 0.028, Color("#4a3f36"), Color(0, 0, 0), 0.0, 22)
	# text bars lower right
	for bi in range(3):
		_box(Vector3(float(bar_ws[bi]) * 0.85, 0.045, 0.02), Vector3(149.40, 2.56 - float(bi) * 0.17, -4.30), bar_m, false)
	# red stamp: DNA-TREFFER (rotated -8 deg)
	var redm := _mat(Color("#b8342c"), 0.6, Color("#b8342c"), 0.45)
	var sb1 := _box(Vector3(1.28, 0.04, 0.025), Vector3(149.15, 2.17, -4.295), redm, false, Vector3(0, 0, deg_to_rad(-8.0)))
	var sb2 := _box(Vector3(1.28, 0.04, 0.025), Vector3(149.15, 1.80, -4.295), redm, false, Vector3(0, 0, deg_to_rad(-8.0)))
	var st := _label_node("DNA-TREFFER", Vector3(149.15, 1.985, -4.25), Color(1.25, 0.32, 0.28), 31, 0.0035, 3, Color("#4a100c"))
	st.rotation.z = deg_to_rad(-8.0)
	add_child(st)
	# ---- ANDERSWO? cyan overlay (t 31.9 - 44)
	var ao1 := _label_node("?", Vector3(148.9, 3.26, -4.14), Color(0.42, 1.36, 1.50), 150, 0.0046, 10, Color("#041a20"))
	add_child(ao1)
	var ao2 := _label_node("ANDERSWO?", Vector3(148.9, 2.42, -4.14), Color(0.50, 1.36, 1.50), 44, 0.0038, 6, Color("#041a20"))
	add_child(ao2)
	var ao_gm := _halo_fx(Vector3(148.9, 3.05, -4.20), Vector2(3.6, 3.8), Color("#3fd8f0"), 0.42, "static", 0.0, 0.0)
	ao1.visible = false
	ao2.visible = false
	fx_vis.append({"items": [{"l": ao1, "la": 1.0}, {"l": ao2, "la": 1.0}, {"m": ao_gm, "b": 0.42}], "t0": 31.9, "t1": 44.0, "speed": 5.5, "phase": 0.0})
	# ---- MATCH! board
	_panel(151.85, 3.22, 3.35, 2.29, Color("#140b1a"), Color("#d94848"))
	_helix_deco(151.85, 3.0, 1.5, -4.45, Color("#ff5f7a"), Color("#ffb070"), 0.72, 1.4, 12)
	var MPZ := -4.24
	_label("MATCH!", Vector3(151.85, 4.02, MPZ), Color(1.30, 0.94, 0.96), 74, 0.0040, 8, Color("#3a0812"))
	_label("PHANTOM-DNA", Vector3(151.85, 3.50, MPZ), Color(1.22, 0.70, 0.72), 40, 0.0036, 5, Color("#2a0810"))
	_label("PROBE: ASYLBEWERBER", Vector3(151.85, 3.10, MPZ), Color(1.02, 0.86, 0.84), 26, 0.0032, 4, Color("#200810"))
	var warn := _box(Vector3(0.36, 0.36, 0.035), Vector3(152.92, 2.44, -4.28), _mat(Color("#f0c14a"), 0.4, Color("#d9a01e"), 0.7), false, Vector3(0, 0, PI * 0.25))
	_label("!", Vector3(152.92, 2.44, -4.24), Color(0.14, 0.10, 0.08), 54, 0.0032)
	_halo_fx(Vector3(151.85, 3.2, -4.22), Vector2(3.6, 2.7), Color("#ff4a4a"), 0.26, "flicker", 9.7, 0.6)
	# ---- desks
	_counter(150.2, -2.7, 6.6, 1.4, 1.25, Color("#7c6a50"), Color("#e8dfc8"))
	_counter(154.0, -2.7, 2.4, 1.2, 1.25, Color("#6d7a6a"), Color("#e8dfc8"))
	var ty := 1.27
	_box(Vector3(1.05, 0.055, 0.74), Vector3(148.45, ty + 0.03, -2.55), _mat(Color("#f6f2e6"), 0.7), true, Vector3(0, 0.1, 0))
	_box(Vector3(1.0, 0.05, 0.70), Vector3(148.68, ty + 0.08, -2.62), _mat(Color("#efe9da"), 0.7), true, Vector3(0, -0.07, 0))
	_box(Vector3(0.9, 0.14, 0.62), Vector3(149.35, ty + 0.07, -2.7), _mat(Color("#d8c9a8"), 0.75), true)
	# phone
	_box(Vector3(0.36, 0.26, 0.36), Vector3(150.1, ty + 0.13, -2.6), _mat(Color("#3a3a46"), 0.55), true)
	_box(Vector3(0.32, 0.10, 0.52), Vector3(150.14, ty + 0.31, -2.62), _mat(Color("#2c2c36"), 0.5), true)
	# red stamp
	_box(Vector3(0.36, 0.24, 0.36), Vector3(151.4, ty + 0.12, -2.5), _mat(Color("#b5483e"), 0.6), true)
	_cyl_p(self, 0.07, 0.07, 0.30, Vector3(151.4, ty + 0.39, -2.5), _mat(Color("#6d4a34"), 0.6), Vector3.ZERO, true, 10)
	_sphere_p(self, 0.11, Vector3(151.4, ty + 0.56, -2.5), _mat(Color("#7a5438"), 0.55), Vector3.ONE, true)
	# computer terminal
	_box(Vector3(1.5, 0.95, 0.5), Vector3(152.0, ty + 0.475, -2.85), _mat(Color("#2c3e55"), 0.55, Color(0, 0, 0), 0.0, 0.2, 0.6), true)
	_box(Vector3(1.26, 0.70, 0.05), Vector3(152.0, ty + 0.56, -2.56), _mat(Color("#39d6c6"), 0.35, Color("#1f9a92"), 0.75), false)
	_label("DNA-VERGLEICH\n100%", Vector3(152.0, ty + 0.58, -2.52), Color(0.72, 1.18, 1.16), 30, 0.0035, 4, Color("#062026"))
	_label("PROBE 40 / 40", Vector3(152.0, ty + 0.26, -2.52), Color(0.86, 1.02, 0.98), 19, 0.0030, 2, Color("#062026"))
	_halo_fx(Vector3(152.0, ty + 0.55, -2.48), Vector2(2.1, 1.5), Color("#39d6c6"), 0.24, "pulse", 2.6, 0.8)
	_box(Vector3(1.2, 0.08, 0.46), Vector3(152.0, ty + 0.04, -2.3), _mat(Color("#dfe4e8"), 0.6), false)
	# warm desk lamp left
	_cyl_p(self, 0.15, 0.17, 0.05, Vector3(149.8, ty + 0.025, -2.62), _mat(Color("#c9a24a"), 0.35, Color("#c9a24a"), 0.4), Vector3.ZERO, false, 16)
	_cyl_p(self, 0.028, 0.028, 0.56, Vector3(149.8, ty + 0.31, -2.62), _mat(Color("#c9a24a"), 0.35, Color("#c9a24a"), 0.4), Vector3.ZERO, false, 10)
	_box(Vector3(0.34, 0.15, 0.30), Vector3(149.8, ty + 0.62, -2.62), _mat(Color("#2f6a4e"), 0.5, Color("#2f6a4e"), 0.5), false)
	_box(Vector3(0.26, 0.04, 0.24), Vector3(149.8, ty + 0.53, -2.62), _mat(Color("#ffe2a0"), 0.3, Color("#ffe2a0"), 2.8), false)
	_halo_fx(Vector3(149.8, 2.05, -2.52), Vector2(2.2, 1.8), Color("#ffd890"), 0.32, "pulse", 1.8, 0.4)
	_omni(Vector3(149.8, 1.95, -2.15), Color("#ffd18a"), 0.95, 6.5, 1.5)
	# ---- filing shelves / crates
	_cabinet(146.2, -3.7, 1.6, 2.6, 1.0, Color("#8c9aa2"))
	_cabinet(153.8, -3.7, 1.6, 2.6, 1.0, Color("#8c9aa2"))
	_box(Vector3(1.2, 0.9, 0.9), Vector3(145.3, 0.45, -1.2), _mat(Color("#7d8a7a"), 0.88), true)
	_box(Vector3(0.95, 0.4, 0.8), Vector3(145.35, 1.1, -1.25), _mat(Color("#8d9a8a"), 0.88), true, Vector3(0, 0.15, 0))
	_box(Vector3(1.1, 0.8, 0.85), Vector3(154.8, 0.4, -1.0), _mat(Color("#7d8a7a"), 0.88), true, Vector3(0, -0.1, 0))
	# ---- ceiling lamps & light
	_pendant(149.6, 5.7, -0.7, Color("#ffd8a0"), 0.28, 1.0)
	_pendant(151.6, 5.7, -0.7, Color("#ffd8a0"), 0.28, 1.0)
	_omni(Vector3(150.4, 5.1, -0.3), Color("#ffd8aa"), 1.5, 11.5, 1.2)
	_omni(Vector3(151.85, 3.2, -2.6), Color("#ff6a6a"), 0.65, 6.5, 1.5)

# ---------------------------------------------------------------- zone 180: sterile swab lab
func _build_zone_180() -> void:
	var zx := 180.0
	var PZ := -4.38
	_tile_floor(zx, Color("#c9e2e4"), Color("#7aa0a8"), Color("#b0d0d4"), 8, 8, 0.28, 0.8)
	_wall_shell(zx, Color("#cfe3e8"), Color("#8fb3bd"), Color("#4a7280"))
	_panel(181.0, 5.36, 4.2, 0.88, Color("#1c4a5a"), Color("#62d6e6"))
	_label("STERIL-LABOR", Vector3(181.0, 5.47, PZ), Color(0.84, 1.06, 1.12), 50, 0.0040, 5, Color("#08242c"))
	_label("DNA-FREIE ZONE · PROBE 40 · STERIL", Vector3(181.0, 5.09, PZ), Color(0.68, 0.90, 0.94), 18, 0.0031)
	_floor_glow(Vector3(180.4, 0, -1.4), Vector2(6.2, 6.4), Color(0.46, 0.88, 1.0, 0.24))
	_floor_glow(Vector3(181.4, 0, -2.0), Vector2(3.8, 3.6), Color(1.0, 0.48, 0.76, 0.16))
	_floor_glow(Vector3(180.2, 0, -0.4), Vector2(5.0, 4.4), Color(0.62, 0.50, 1.0, 0.20))
	_floor_glow(Vector3(180.5, 0, -3.4), Vector2(4.6, 2.6), Color(0.36, 0.96, 0.74, 0.14))
	# ---- poster: BAUMWOLLE-TUPFER (compact, sits inside every framing; swab tip stays clear of the headline)
	_panel(180.05, 3.12, 3.8, 3.0, Color("#0d3440"), Color("#4fd6c8"))
	_label("BAUMWOLLE-TUPFER", Vector3(180.0, 4.30, PZ), Color(0.86, 1.02, 1.04), 35, 0.0038, 4, Color("#062228"))
	_label("WATTETRÄGER · 100% STERIL", Vector3(180.0, 3.99, PZ), Color(0.62, 0.86, 0.88), 18, 0.0030)
	# swab drawing on the left of the poster
	_box(Vector3(0.07, 1.15, 0.04), Vector3(178.66, 2.66, -4.30), _mat(Color("#e9e4d4"), 0.5), false)
	_box(Vector3(0.21, 0.42, 0.05), Vector3(178.66, 3.43, -4.28), _mat(Color("#fff6e6"), 0.45, Color("#dff6ff"), 0.55), false)
	_halo_fx(Vector3(178.66, 3.43, -4.24), Vector2(0.74, 0.74), Color("#6ff4ff"), 0.34, "pulse", 1.9, 0.4)
	for bi in range(4):
		_box(Vector3(1.30 - float(bi % 2) * 0.35, 0.055, 0.02), Vector3(180.70, 3.32 - float(bi) * 0.16, -4.30), _mat(Color("#7fb2b8"), 0.8), false)
	var yq := _label_node("DNA BLEIBT!", Vector3(181.15, 2.42, -4.29), Color(1.28, 1.12, 0.40), 30, 0.0038, 5, Color("#2a2008"))
	yq.rotation.z = deg_to_rad(-4.0)
	add_child(yq)
	_label("100% STERIL · DNA · ?", Vector3(180.72, 2.02, PZ), Color(0.86, 1.04, 1.0), 21, 0.0032, 3, Color("#062228"))
	# green STERILE badge (top-left of the poster)
	_box(Vector3(0.86, 0.30, 0.04), Vector3(178.68, 4.30, -4.31), _mat(Color("#2f9a5a"), 0.5, Color("#2f9a5a"), 0.6), false)
	_label("STERILE", Vector3(178.68, 4.30, -4.27), Color(0.96, 1.06, 0.98), 20, 0.0031, 3, Color("#0c2a18"))
	_halo_fx(Vector3(180.05, 3.1, -4.25), Vector2(3.9, 3.1), Color("#4fe09a"), 0.20, "pulse", 1.6, 0.2)
	# ---- hero giant swab tilted across the lab
	var swab := Node3D.new()
	swab.position = Vector3(180.35, 2.85, -3.65)
	swab.rotation.z = -0.6
	add_child(swab)
	_cyl_p(swab, 0.085, 0.085, 3.0, Vector3(0, 0.25, 0), _mat(Color("#e9e4d6"), 0.45), Vector3.ZERO, false, 14)
	_cyl_p(swab, 0.19, 0.15, 0.92, Vector3(0, 2.15, 0), _mat(Color("#fbf7ea"), 0.55, Color("#cfefff"), 0.35), Vector3.ZERO, false, 18)
	_sphere_p(swab, 0.20, Vector3(0, 2.60, 0), _mat(Color("#fbf7ea"), 0.55, Color("#cfefff"), 0.4), Vector3(1.0, 0.85, 1.0), false)
	# DNA beads spiralling round the cotton tip
	var bead_a := _mat(Color("#6ff4ff"), 0.3, Color("#6ff4ff"), 1.9)
	var bead_b := _mat(Color("#ff7ad0"), 0.3, Color("#ff7ad0"), 1.9)
	for i in range(11):
		var u: float = float(i) / 10.0
		var by: float = 1.55 + u * 1.08
		var bang: float = u * TAU * 1.7
		var br: float = 0.37
		_sphere_p(swab, 0.058, Vector3(cos(bang) * br, by, sin(bang) * br), bead_a, Vector3.ONE, false)
		_sphere_p(swab, 0.058, Vector3(-cos(bang) * br, by, -sin(bang) * br), bead_b, Vector3.ONE, false)
	_halo_fx(Vector3(181.65, 4.95, -3.30), Vector2(2.6, 2.6), Color("#6ff4ff"), 0.42, "pulse", 1.9, 0.2)
	_halo_fx(Vector3(181.78, 4.70, -3.42), Vector2(1.7, 1.7), Color("#ff7ad0"), 0.34, "pulse", 2.3, 1.1)
	_halo_fx(Vector3(181.72, 4.92, -3.36), Vector2(0.9, 0.9), Color("#f4feff"), 0.42, "pulse", 2.8, 0.5)
	# sparkles round the tip
	var spk := [[181.2, 4.25, -3.2, 0], [182.35, 5.05, -3.4, 1], [181.95, 5.62, -3.5, 0], [180.95, 5.22, -3.3, 1],
		[182.5, 4.55, -3.3, 0], [181.15, 5.02, -3.2, 0], [182.05, 4.35, -3.4, 1]]
	for si in range(spk.size()):
		var sk: Array = spk[si]
		var sc: Color = Color("#6ff4ff") if int(sk[3]) == 0 else Color("#ff7ad0")
		_halo_fx(Vector3(float(sk[0]), float(sk[1]), float(sk[2])), Vector2(0.58, 0.58), sc, 0.60, "blink", 2.0 + float(si) * 0.37, float(si) * 0.9)
	_omni(Vector3(181.6, 4.5, -2.9), Color("#5fe6ff"), 0.9, 6.5, 1.5)
	# ---- four smaller swabs on the bench
	_small_swab(177.95, 1.32, -2.75, 0.26, 1.45, Color("#6ff4ff"), 0.32)
	_small_swab(178.65, 1.32, -2.75, 0.32, 1.38, Color("#ff7ad0"), 0.32)
	_small_swab(182.15, 1.32, -2.75, -0.28, 1.42, Color("#6ff4ff"), 0.32)
	_small_swab(182.85, 1.32, -2.75, -0.34, 1.35, Color("#ff7ad0"), 0.32)
	# ---- benches
	_counter(180.6, -2.9, 5.4, 1.5, 1.3, Color("#8fb0ba"), Color("#eef8fa"))
	_counter(184.2, -2.8, 2.6, 1.3, 1.3, Color("#8fb0ba"), Color("#eef8fa"))
	var ty := 1.32
	_box(Vector3(1.6, 0.16, 1.0), Vector3(178.3, ty + 0.08, -2.85), _mat(Color("#d8ecf0"), 0.6), true)
	_box(Vector3(1.6, 0.16, 1.0), Vector3(181.6, ty + 0.08, -2.85), _mat(Color("#d8ecf0"), 0.6), true)
	_cyl_p(self, 0.085, 0.085, 0.60, Vector3(177.7, ty + 0.42, -2.7), _mat(Color("#7fd6e6"), 0.3, Color("#7fd6e6"), 1.1), Vector3.ZERO, true, 12)
	_halo_fx(Vector3(177.7, ty + 0.78, -2.66), Vector2(0.50, 0.50), Color("#7fd6e6"), 0.32, "pulse", 2.0, 0.3)
	_cyl_p(self, 0.085, 0.085, 0.60, Vector3(183.4, ty + 0.42, -2.7), _mat(Color("#ff8ac0"), 0.3, Color("#ff8ac0"), 1.1), Vector3.ZERO, true, 12)
	_halo_fx(Vector3(183.4, ty + 0.78, -2.66), Vector2(0.50, 0.50), Color("#ff8ac0"), 0.32, "pulse", 2.2, 1.1)
	_cyl_p(self, 0.085, 0.085, 0.56, Vector3(183.8, ty + 0.40, -2.72), _mat(Color("#ffd36a"), 0.3, Color("#ffd36a"), 1.1), Vector3.ZERO, true, 12)
	_halo_fx(Vector3(183.8, ty + 0.74, -2.68), Vector2(0.50, 0.50), Color("#ffd36a"), 0.30, "pulse", 2.4, 0.6)
	_box(Vector3(1.4, 0.14, 0.75), Vector3(185.3, ty + 0.07, -2.75), _mat(Color("#a7c4cc"), 0.6), true)
	for rx in [184.9, 185.35]:
		var rc := Color("#39c7d8") if rx < 185.0 else Color("#b9f0e6")
		_cyl_p(self, 0.085, 0.085, 0.58, Vector3(rx, ty + 0.46, -2.75), _mat(rc, 0.3, rc, 1.0), Vector3.ZERO, true, 12)
		_halo_fx(Vector3(rx, ty + 0.82, -2.70), Vector2(0.46, 0.46), rc, 0.30, "pulse", 2.0, rx)
	# ---- UV lamp bar overhead
	_box(Vector3(5.2, 0.40, 0.80), Vector3(180.5, 5.55, -1.4), _mat(Color("#5a4a8a"), 0.6), false)
	_box(Vector3(4.6, 0.14, 0.08), Vector3(180.5, 5.49, -0.97), _mat(Color("#d8b8ff"), 0.3, Color("#c8a8ff"), 3.0), false)
	_halo_fx(Vector3(180.5, 5.15, -1.3), Vector2(3.0, 1.7), Color("#b28cff"), 0.30, "pulse", 1.8, 0.0)
	for ux in [178.9, 180.5, 182.1]:
		_halo_fx(Vector3(ux, 5.1, -1.15), Vector2(2.2, 1.7), Color("#b28cff"), 0.22, "pulse", 1.8, ux)
	_omni(Vector3(180.5, 4.9, -0.7), Color("#b28cff"), 1.15, 9.5, 1.4)
	# ---- cabinets / shelves / badges
	_cabinet(174.4, -3.7, 1.6, 2.6, 1.0, Color("#a9c0c8"))
	_cabinet(186.0, -3.7, 1.6, 2.6, 1.0, Color("#a9c0c8"))
	_panel(177.15, 3.25, 1.15, 0.44, Color("#1c6a4e"), Color("#8fe0b0"), -4.53, 0.035)
	_label("STERILE", Vector3(177.15, 3.25, -4.42), Color(0.92, 1.06, 0.98), 30, 0.0034, 3, Color("#0c2a18"))
	# standing STERILE sign far left (old mark)
	_cyl_p(self, 0.045, 0.055, 2.4, Vector3(176.2, 1.2, -0.6), _mat(Color("#243034"), 0.6), Vector3.ZERO, true, 10)
	_panel(176.2, 2.72, 2.2, 0.56, Color("#1c6a4e"), Color("#8fe0b0"), -0.6, 0.035)
	_label("STERILE", Vector3(176.2, 2.72, -0.50), Color(0.92, 1.06, 0.98), 46, 0.0038, 4, Color("#0c2a18"))
	# ---- light
	_box(Vector3(2.6, 0.08, 0.8), Vector3(178.9, 6.3, -0.8), _mat(Color("#d8f6ff"), 0.4, Color("#c8eeff"), 1.2), false)
	_box(Vector3(2.6, 0.08, 0.8), Vector3(182.1, 6.3, -0.8), _mat(Color("#d8f6ff"), 0.4, Color("#c8eeff"), 1.2), false)
	_halo_fx(Vector3(178.9, 6.2, -0.7), Vector2(3.0, 1.2), Color("#bfeaff"), 0.18, "pulse", 1.3, 0.2)
	_halo_fx(Vector3(182.1, 6.2, -0.7), Vector2(3.0, 1.2), Color("#bfeaff"), 0.18, "pulse", 1.3, 1.0)
	_omni(Vector3(180.3, 5.1, -0.2), Color("#d8f4ff"), 1.45, 11.5, 1.2)

# ---------------------------------------------------------------- zone 210: swab packing factory
func _carton_box(abs_x: float, z: float, base_y: float, w: float, col: Color, ry: float) -> void:
	_box(Vector3(w, 0.8, 0.85), Vector3(abs_x, base_y + 0.4, z), _mat(col, 0.88), true, Vector3(0, ry, 0))
	_box(Vector3(w * 0.16, 0.82, 0.87), Vector3(abs_x, base_y + 0.405, z), _mat(col.lightened(0.18), 0.75), false, Vector3(0, ry, 0))
	_box(Vector3(0.40, 0.24, 0.035), Vector3(abs_x, base_y + 0.42, z + 0.44), _mat(Color("#f2eedc"), 0.8), false, Vector3(0, ry, 0))
	_label("SWABS", Vector3(abs_x, base_y + 0.42, z + 0.465), Color(0.16, 0.30, 0.24), 17, 0.0029)

func _build_zone_210() -> void:
	var zx := 210.0
	var PZ := -4.38
	_tile_floor(zx, Color("#d1deca"), Color("#80967e"), Color("#b8ccb4"), 8, 8, 0.46, 0.52)
	_wall_shell(zx, Color("#cfe0cf"), Color("#8fa392"), Color("#4f6458"))
	_panel(211.18, 5.35, 2.0, 0.74, Color("#1c5548"), Color("#e8c15a"))
	_label("SWAB PACKING", Vector3(211.18, 5.43, PZ), Color(1.10, 1.02, 0.78), 34, 0.0040, 5, Color("#0c241c"))
	_label("WERK 3 · STERILE FERTIGUNG · DNA-FREI", Vector3(211.18, 5.14, PZ), Color(0.86, 0.88, 0.64), 11, 0.0031)
	_floor_glow(Vector3(210.8, 0, -1.0), Vector2(7.4, 6.0), Color(1.0, 0.82, 0.52, 0.26))
	_floor_glow(Vector3(213.1, 0, -1.8), Vector2(3.6, 4.0), Color(1.0, 0.86, 0.56, 0.18))
	_floor_glow(Vector3(211.4, 0, 0.2), Vector2(4.0, 4.0), Color(0.48, 0.86, 1.0, 0.12))
	# ---- packing poster (compact column under the header plaque, stays whole in every shot 22-27)
	var CX := 211.18
	_panel(CX, 3.25, 2.3, 3.3, Color("#f0ead6"), Color("#2f8a6e"), -4.56, 0.055)
	var PPZ := -4.40
	_label("SWAB PACKING", Vector3(CX, 4.60, PPZ), Color(0.10, 0.34, 0.28), 34, 0.0039)
	_box(Vector3(1.9, 0.045, 0.02), Vector3(CX, 4.30, -4.42), _mat(Color("#2f8a6e"), 0.7), false)
	var st_cols := [Color("#dcebdc"), Color("#cfe6e6"), Color("#f2e3bd")]
	var st_txt := ["1\nTUPFER", "2\nVERPACKEN", "3\nVERSAND"]
	for si in range(3):
		var sx: float = 210.63 + float(si) * 0.55
		_box(Vector3(0.49, 0.86, 0.035), Vector3(sx, 3.66, -4.42), _mat(st_cols[si], 0.75), false)
		_label(st_txt[si], Vector3(sx, 3.66, -4.39), Color(0.10, 0.26, 0.22), 14, 0.0030)
	_label("100% STERIL", Vector3(CX, 2.86, PPZ), Color(0.12, 0.54, 0.36), 36, 0.0039)
	_label("JEDE TÜTE · JEDER TUPFER", Vector3(CX, 2.44, PPZ), Color(0.16, 0.28, 0.24), 17, 0.0032)
	_label("DNA-FREI GARANTIERT", Vector3(CX, 2.16, PPZ), Color(0.30, 0.40, 0.34), 14, 0.0030)
	_halo_fx(Vector3(CX, 3.2, -4.44), Vector2(2.6, 3.4), Color("#ffe2a0"), 0.16, "pulse", 1.5, 0.5)
	# ---- conveyor
	_counter(211.4, -1.7, 8.6, 1.6, 1.05, Color("#5f7d78"), Color("#9fb3ad"))
	_box(Vector3(7.6, 0.14, 1.42), Vector3(211.0, 1.13, -1.7), _mat(Color("#2f3a3c"), 0.65), true)
	_box(Vector3(7.6, 0.16, 0.10), Vector3(211.0, 1.17, -0.95), _mat(Color("#47605b"), 0.6), true)
	_box(Vector3(7.6, 0.16, 0.10), Vector3(211.0, 1.17, -2.45), _mat(Color("#47605b"), 0.6), true)
	for i in range(9):
		var slx: float = 207.5 + float(i) * 0.86
		_box(Vector3(0.11, 0.02, 1.36), Vector3(slx, 1.207, -1.7), _mat(Color("#3f4d50"), 0.55), false)
	# swabs lying along the belt
	for i in range(12):
		var xw: float = 207.65 + float(i) * 0.57
		_cyl_p(self, 0.026, 0.026, 0.62, Vector3(xw, 1.255, -1.08), _mat(Color("#f2eee2"), 0.5), Vector3(0, 0, PI * 0.5), false, 8)
		_sphere_p(self, 0.052, Vector3(xw + 0.35, 1.255, -1.08), _mat(Color("#fbf7ec"), 0.55, Color("#dff6ff"), 0.3), Vector3(1.3, 1.0, 1.0), false)
		if i % 3 == 0:
			_halo_fx(Vector3(xw + 0.35, 1.27, -1.04), Vector2(0.52, 0.52), Color("#6ff4ff"), 0.32, "pulse", 2.2, xw)
	# six sterile swab boxes on the belt
	for i in range(6):
		var bx: float = 207.9 + float(i) * 1.3
		var bc := Color("#eef3f2") if i % 2 == 0 else Color("#dfeae6")
		_box(Vector3(1.05, 0.42, 0.80), Vector3(bx, 1.41, -1.65), _mat(bc, 0.72), true)
		_box(Vector3(0.46, 0.06, 0.03), Vector3(bx, 1.29, -1.24), _mat(Color("#2f8a7a"), 0.5, Color("#2f8a7a"), 0.4), false)
		_label("STERILE\nSWABS", Vector3(bx, 1.44, -1.235), Color(0.10, 0.32, 0.25), 20, 0.0031)
	# ---- little ghost mascot (bobs above the line)
	var gn := Node3D.new()
	gn.position = Vector3(211.42, 3.4, 1.15)
	add_child(gn)
	var gm := StandardMaterial3D.new()
	gm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	gm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	gm.albedo_texture = _ghost_tex()
	gm.albedo_color = Color(1.0, 1.0, 1.0, 1.0)
	gm.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	var gq := QuadMesh.new()
	gq.size = Vector2(0.95, 1.21)
	gq.material = gm
	var gmi := MeshInstance3D.new()
	gmi.mesh = gq
	gmi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	gn.add_child(gmi)
	_halo_fx(Vector3(211.42, 3.4, 1.02), Vector2(1.9, 1.9), Color("#6ff4ff"), 0.42, "pulse", 1.7, 0.3)
	fx_bob.append([gn, Vector3(211.42, 3.4, 1.15), 0.11, 2.1, 0.055, 1.6])
	# ---- cartons
	_carton_box(207.5, -0.5, 0.0, 1.0, Color("#c79a5e"), 0.0)
	_carton_box(207.55, -0.52, 0.8, 1.0, Color("#d2a66a"), 0.12)
	_carton_box(208.4, 2.5, 0.0, 1.0, Color("#c79a5e"), 0.0)
	_carton_box(208.45, 2.5, 0.8, 0.92, Color("#d2a66a"), -0.10)
	_carton_box(214.8, 0.2, 0.0, 1.02, Color("#c79a5e"), 0.06)
	_carton_box(214.85, 0.15, 0.85, 1.0, Color("#d2a66a"), 0.14)
	# ---- shelf rack and side counter (far right, outside main camera)
	_cabinet(218.8, -3.2, 1.8, 3.8, 0.9, Color("#9fb3a7"))
	_box(Vector3(1.1, 0.7, 0.7), Vector3(218.8, 0.75, -2.6), _mat(Color("#d2a66a"), 0.85), true)
	_box(Vector3(1.1, 0.7, 0.7), Vector3(218.8, 1.9, -2.6), _mat(Color("#c79a5e"), 0.85), true)
	_box(Vector3(1.1, 0.7, 0.7), Vector3(218.8, 3.05, -2.6), _mat(Color("#d2a66a"), 0.85), true)
	_counter(216.0, -2.6, 2.6, 1.3, 1.2, Color("#6d8a7e"), Color("#c9d6cc"))
	# ---- overhead industrial lamps (warm pools)
	for lx in [209.2, 213.0]:
		_cyl_p(self, 0.028, 0.028, 2.75, Vector3(lx, 6.95, -1.3), _mat(Color("#141a18"), 0.6), Vector3.ZERO, false, 8)
		_cyl_p(self, 0.16, 0.52, 0.36, Vector3(lx, 5.45, -1.3), _mat(Color("#284a42"), 0.55, Color(0, 0, 0), 0.0, 0.3, 0.6), Vector3.ZERO, false, 18)
		_sphere_p(self, 0.14, Vector3(lx, 5.26, -1.3), _mat(Color("#ffe0a0"), 0.25, Color("#ffe0a0"), 3.2), Vector3.ONE, false)
		_halo_fx(Vector3(lx, 5.22, -1.25), Vector2(3.0, 2.6), Color("#ffe0a0"), 0.34, "pulse", 1.4, lx)
	_omni(Vector3(210.9, 4.8, -0.8), Color("#ffe0a0"), 1.55, 11.5, 1.2)
	_omni(Vector3(212.4, 3.6, -3.0), Color("#ffdca0"), 0.65, 7.0, 1.5)
	# ceiling pipes
	_cyl_p(self, 0.11, 0.11, 15.0, Vector3(210.0, 6.45, -3.1), _mat(Color("#6a8784"), 0.55, Color(0, 0, 0), 0.0, 0.25, 0.6), Vector3(0, 0, PI * 0.5), false, 12)
	_cyl_p(self, 0.07, 0.07, 15.0, Vector3(210.0, 6.25, -2.95), _mat(Color("#587572"), 0.55, Color(0, 0, 0), 0.0, 0.25, 0.6), Vector3(0, 0, PI * 0.5), false, 10)
	for jx in [205.4, 209.0, 212.6, 216.0]:
		_box(Vector3(0.14, 0.56, 0.34), Vector3(jx, 6.35, -3.02), _mat(Color("#3f5856"), 0.6), false)

# ================================================================ PANTS HD-2D sets (v3, 56-shot storyboard)
# x = 240 parlour, 270 wash-line yard, 300 ragwort pasture, 330 cowshed dairy, 360 government office,
# 390 sprayed field (morning), 420 village store, 450 sprayed field at dusk.
# Boxed dollhouse rooms: back wall z=-4.6, side walls +-5.2 out to z=2.0, ceiling 6.4.
# All FX are pure functions of t; the fx_vis windows follow the 56-shot times from films/pants-hd2d/story.py.

const ROOM_HX := 5.2
const ROOM_ZB := -4.6
const ROOM_ZF := 2.0
const ROOM_H := 6.4

# ---------------------------------------------------------------- shared set helpers
func _room(zx: float, wall: Color, low: Color, trim: Color, floor_a: Color, floor_b: Color, extra_w: float = 0.0) -> void:
	var hx := ROOM_HX + extra_w
	_wall_shell(zx, wall, low, trim, ROOM_H, hx)
	_tile_floor(zx, floor_a, floor_a.darkened(0.35), floor_b, 9, 9, 0.5, 0.45)
	for sx in [-1.0, 1.0]:
		_box(Vector3(0.22, ROOM_H, ROOM_ZF - ROOM_ZB), Vector3(zx + sx * hx, ROOM_H * 0.5, (ROOM_ZF + ROOM_ZB) * 0.5), _mat(wall.darkened(0.18), 0.94), true)
		_box(Vector3(0.30, 1.10, ROOM_ZF - ROOM_ZB), Vector3(zx + sx * (hx - 0.02), 0.55, (ROOM_ZF + ROOM_ZB) * 0.5), _mat(low, 0.9), false)
		_box(Vector3(0.24, 0.10, ROOM_ZF - ROOM_ZB), Vector3(zx + sx * (hx - 0.02), 1.14, (ROOM_ZF + ROOM_ZB) * 0.5), _mat(trim, 0.85), false)
	_box(Vector3(hx * 2.0, 0.20, ROOM_ZF - ROOM_ZB), Vector3(zx, ROOM_H, (ROOM_ZF + ROOM_ZB) * 0.5), _mat(trim.darkened(0.35), 0.95), false)
	for bz in [ROOM_ZB + 1.1, ROOM_ZB + 3.4, ROOM_ZB + 5.6]:
		_box(Vector3(hx * 2.0, 0.16, 0.22), Vector3(zx, ROOM_H - 0.12, bz), _mat(trim.darkened(0.5), 0.95), false)
	_box(Vector3(hx * 2.0, 0.12, 0.08), Vector3(zx, 1.24, ROOM_ZB + 0.06), _mat(trim, 0.85), false)

func _window(zx_f: float, wx: float, cy: float, w: float, h: float, frame: Color, glow: Color, curtain: Color) -> void:
	_panel(wx, cy, w, h, Color("#0e1a26"), frame, ROOM_ZB + 0.02, 0.07)
	_box(Vector3(w - 0.16, h - 0.16, 0.04), Vector3(wx, cy, ROOM_ZB + 0.10), _mat(glow, 0.15, glow, 0.55), false)
	_box(Vector3(0.05, h - 0.16, 0.03), Vector3(wx, cy, ROOM_ZB + 0.13), _mat(frame, 0.7), false)
	_box(Vector3(w - 0.16, 0.05, 0.03), Vector3(wx, cy, ROOM_ZB + 0.13), _mat(frame, 0.7), false)
	_box(Vector3(w + 0.24, 0.10, 0.20), Vector3(wx, cy - h * 0.5 - 0.05, ROOM_ZB + 0.12), _mat(frame.darkened(0.15), 0.85), false)
	for sx in [-1.0, 1.0]:
		_box(Vector3(w * 0.22, h + 0.24, 0.05), Vector3(wx + sx * (w * 0.5 + w * 0.11), cy, ROOM_ZB + 0.16), _mat(curtain, 0.9), false)

func _shelf_row(zx: float, wx: float, cy: float, w: float, wood: Color, goods: Array) -> void:
	_box(Vector3(w, 0.07, 0.40), Vector3(wx, cy, ROOM_ZB + 0.34), _mat(wood, 0.85), true)
	var n: int = goods.size()
	var step := w / float(maxi(1, n))
	for i in range(n):
		var gx: float = wx - w * 0.5 + step * (float(i) + 0.5)
		var gc: Color = goods[i]
		if gc == Color(0, 0, 0):
			continue
		_box(Vector3(step * 0.62, 0.34, 0.28), Vector3(gx, cy + 0.21, ROOM_ZB + 0.36), _mat(gc, 0.75), false)
		_box(Vector3(step * 0.64, 0.08, 0.30), Vector3(gx, cy + 0.39, ROOM_ZB + 0.36), _mat(gc.darkened(0.3), 0.8), false)
		_box(Vector3(step * 0.34, 0.10, 0.02), Vector3(gx, cy + 0.20, ROOM_ZB + 0.51), _mat(Color("#f2ecdc"), 0.9), false)
	for bx in [-w * 0.42, 0.0, w * 0.42]:
		_box(Vector3(0.05, 0.24, 0.05), Vector3(wx + bx, cy - 0.15, ROOM_ZB + 0.16), _mat(wood.darkened(0.2), 0.85), false)

func _chair(zx: float, cx: float, cz: float, col: Color, ry: float = 0.0) -> void:
	var piv := Node3D.new()
	piv.position = Vector3(cx, 0, cz)
	piv.rotation.y = ry
	add_child(piv)
	_box_p(piv, Vector3(0.66, 0.08, 0.62), Vector3(0, 0.52, 0), _mat(col, 0.9), true)
	for lx in [-0.26, 0.26]:
		for lz in [-0.24, 0.24]:
			_box_p(piv, Vector3(0.06, 0.52, 0.06), Vector3(lx, 0.26, lz), _mat(col.darkened(0.3), 0.9), true)
	_box_p(piv, Vector3(0.66, 0.62, 0.07), Vector3(0, 0.90, -0.26), _mat(col, 0.9), true)

func _table(zx: float, cx: float, cz: float, w: float, d: float, col: Color) -> void:
	_box(Vector3(w, 0.09, d), Vector3(cx, 1.02, cz), _mat(col, 0.85), true)
	for lx in [-1.0, 1.0]:
		for lz in [-1.0, 1.0]:
			_box(Vector3(0.10, 1.0, 0.10), Vector3(cx + lx * (w * 0.5 - 0.14), 0.50, cz + lz * (d * 0.5 - 0.14)), _mat(col.darkened(0.3), 0.9), true)

func _lamp_ceiling(zx: float, cx: float, cz: float, col: Color, halo_a: float) -> void:
	_cyl_p(self, 0.02, 0.02, ROOM_H - 5.55, Vector3(cx, (ROOM_H + 5.55) * 0.5, cz), _mat(Color("#2a2420"), 0.7), Vector3.ZERO, false, 6)
	_cyl_p(self, 0.06, 0.34, 0.26, Vector3(cx, 5.46, cz), _mat(Color("#3a2f22"), 0.6), Vector3.ZERO, false, 14)
	_sphere_p(self, 0.10, Vector3(cx, 5.34, cz), _mat(col, 0.3, col, 3.0), Vector3.ONE, false)
	_halo_fx(Vector3(cx, 5.30, cz), Vector2(2.2, 2.2), col, halo_a, "pulse", 1.3, cx)

# ---------------------------------------------------------------- decor kit (rich dressing for every set)
func _picture(abs_x: float, cy: float, w: float, h: float, inner: Color, frame: Color, z: float = ROOM_ZB + 0.08) -> void:
	_panel(abs_x, cy, w, h, inner, frame, z, 0.05)
	_box(Vector3(w * 0.62, h * 0.40, 0.03), Vector3(abs_x, cy + h * 0.06, z + 0.11), _mat(inner.lightened(0.20), 0.9), false)
	_box(Vector3(w * 0.40, h * 0.16, 0.03), Vector3(abs_x - w * 0.02, cy + h * 0.30, z + 0.11), _mat(inner.darkened(0.25), 0.9), false)
	_sphere_p(self, w * 0.13, Vector3(abs_x - w * 0.18, cy + h * 0.16, z + 0.13), _mat(Color("#d9b98a"), 0.9), Vector3(1.0, 1.0, 0.25), false)

func _pot_plant(abs_x: float, base_y: float, cz: float, sc: float, leaf: Color = Color("#4f7a3a")) -> void:
	_cyl_p(self, 0.20 * sc, 0.15 * sc, 0.30 * sc, Vector3(abs_x, base_y + 0.15 * sc, cz), _mat(Color("#b56a44"), 0.9), Vector3.ZERO, true, 14)
	_cyl_p(self, 0.23 * sc, 0.21 * sc, 0.06 * sc, Vector3(abs_x, base_y + 0.31 * sc, cz), _mat(Color("#c47a50"), 0.9), Vector3.ZERO, false, 14)
	for i in 6:
		var a := float(i) * 1.05 + 0.3
		_sphere_p(self, 0.17 * sc, Vector3(abs_x + cos(a) * 0.16 * sc, base_y + 0.44 * sc + 0.05 * sc * float(i % 2), cz + sin(a) * 0.16 * sc),
			_mat(leaf if i % 2 == 0 else leaf.lightened(0.14), 0.92), Vector3(1.0, 0.75, 1.0), false)

func _bush(abs_x: float, cz: float, r: float, col: Color, y: float = 0.0) -> void:
	_sphere_p(self, r, Vector3(abs_x, y + r * 0.45, cz), _mat(col, 0.95), Vector3(1.25, 0.72, 0.9), false)

func _tree(abs_x: float, cz: float, h: float, trunk: Color, leaf: Color) -> void:
	_cyl_p(self, 0.055 * h, 0.085 * h, h * 0.52, Vector3(abs_x, h * 0.26, cz), _mat(trunk, 0.95), Vector3.ZERO, true, 12)
	for cl in [[0.0, 0.80, 0.0, 0.33, 0.0], [-0.22, 0.68, 0.05, 0.24, 0.10], [0.24, 0.70, 0.03, 0.25, -0.10], [0.0, 0.97, -0.04, 0.21, 0.05], [0.12, 0.86, 0.14, 0.19, -0.12], [-0.10, 0.86, -0.12, 0.18, 0.12]]:
		_sphere_p(self, h * float(cl[3]), Vector3(abs_x + h * float(cl[0]), h * float(cl[1]), cz + h * 0.12 * float(cl[4])),
			_mat(leaf.lightened(maxf(0.0, float(cl[4]) * 0.4)), 0.95), Vector3(1.0, 0.84, 0.92), true)

func _fence(zx: float, x0: float, x1: float, cz: float, h: float, col: Color, step: float = 2.0) -> void:
	var n := int(round((x1 - x0) / step))
	for i in range(n + 1):
		var fx := x0 + float(i) * step
		_cyl_p(self, 0.05, 0.06, h, Vector3(zx + fx, h * 0.5, cz), _mat(col, 0.92), Vector3.ZERO, false, 6)
	_box(Vector3(x1 - x0 + 0.2, 0.06, 0.06), Vector3(zx + (x0 + x1) * 0.5, h * 0.80, cz), _mat(col, 0.92), false)
	_box(Vector3(x1 - x0 + 0.2, 0.06, 0.06), Vector3(zx + (x0 + x1) * 0.5, h * 0.48, cz), _mat(col, 0.92), false)

func _sky_wall(abs_x: float, w: float, h: float, cy: float, cz: float, c_top: Color, c_mid: Color, c_bot: Color, y_mid: float = 14.0, y_low: float = 5.0) -> void:
	# ONE big unshaded wall with the gradient defined by WORLD height (no seams anywhere)
	var n := 256
	var img := Image.create(4, n, false, Image.FORMAT_RGB8)
	for y in n:
		var wy: float = cy + h * 0.5 - (float(y) / float(n - 1)) * h
		var c: Color
		if wy >= y_mid:
			c = c_top
		elif wy >= y_low:
			c = c_top.lerp(c_mid, smoothstep(0.0, 1.0, (y_mid - wy) / maxf(0.1, y_mid - y_low)))
		else:
			c = c_mid.lerp(c_bot, smoothstep(0.0, 1.0, clampf((y_low - wy) / maxf(0.1, y_low + 6.0), 0.0, 1.0)))
		for x in 4:
			img.set_pixel(x, y, c)
	var tex := ImageTexture.create_from_image(img)
	var m := StandardMaterial3D.new()
	m.albedo_texture = tex
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR
	var mi := MeshInstance3D.new()
	var q := QuadMesh.new()
	q.size = Vector2(w, h)
	q.material = m
	mi.mesh = q
	mi.position = Vector3(abs_x, cy, cz)
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(mi)

func _cloud(abs_x: float, y: float, cz: float, w: float, col: Color = Color("#ffffff")) -> void:
	for i in 5:
		var ox := (float(i) - 2.0) * w * 0.20
		_sphere_p(self, w * (0.15 + 0.06 * float((i * 7) % 3)), Vector3(abs_x + ox, y + (0.06 * w if i % 2 == 0 else 0.0), cz), _mat(col, 1.0), Vector3(1.35, 0.5, 0.6), false)

func _sun(abs_x: float, y: float, cz: float, r: float, col: Color, glow_col: Color, glow_a: float) -> void:
	_sphere_p(self, r * 2.05, Vector3(abs_x, y, cz - 0.16), _mat(glow_col.lerp(col, 0.30), 1.0), Vector3(1.0, 1.0, 0.08), false)
	_sphere_p(self, r * 1.45, Vector3(abs_x, y, cz - 0.08), _mat(glow_col.lerp(col, 0.62), 1.0), Vector3(1.0, 1.0, 0.08), false)
	_sphere_p(self, r, Vector3(abs_x, y, cz), _mat(col, 0.4, col, 2.6), Vector3.ONE, false)

func _grass_tufts(zx: float, n: int, x0: float, x1: float, z0: float, z1: float, col: Color, h: float = 0.34) -> void:
	for i in n:
		var gx := x0 + fmod(float(i) * 3.71 + 0.37, maxf(0.1, x1 - x0))
		var gz := z0 + fmod(float(i) * 5.33 + 0.11, maxf(0.1, z1 - z0))
		for b in 3:
			var a := float(b) * 0.6 + float(i) * 0.3
			_box(Vector3(0.05, h * (0.75 + 0.2 * float(b)), 0.05), Vector3(zx + gx + cos(a) * 0.08, h * 0.38, gz + sin(a) * 0.08),
				_mat(col if (i + b) % 2 == 0 else col.lightened(0.14), 0.95), false, Vector3(0.18 * sin(a), 0, 0.18 * cos(a)))

func _flower_dot(abs_x: float, y: float, cz: float, col: Color, sc: float = 1.0) -> void:
	_cyl_p(self, 0.016 * sc, 0.018 * sc, 0.34 * sc, Vector3(abs_x, y + 0.17 * sc, cz), _mat(Color("#5a8a3a"), 0.9), Vector3.ZERO, false, 5)
	_disc(abs_x, y + 0.35 * sc, cz, 0.085 * sc, col, col, 0.12, 10)
	_sphere_p(self, 0.035 * sc, Vector3(abs_x, y + 0.38 * sc, cz), _mat(Color("#f2c020"), 0.8), Vector3(1, 0.6, 1), false)

func _barrel(abs_x: float, cz: float, sc: float, col: Color, y: float = 0.0) -> void:
	_cyl_p(self, 0.42 * sc, 0.38 * sc, 0.95 * sc, Vector3(abs_x, y + 0.475 * sc, cz), _mat(col, 0.9), Vector3.ZERO, true, 16)
	_cyl_p(self, 0.44 * sc, 0.44 * sc, 0.07 * sc, Vector3(abs_x, y + 0.78 * sc, cz), _mat(Color("#4a4038"), 0.7), Vector3.ZERO, false, 16)
	_cyl_p(self, 0.43 * sc, 0.43 * sc, 0.07 * sc, Vector3(abs_x, y + 0.22 * sc, cz), _mat(Color("#4a4038"), 0.7), Vector3.ZERO, false, 16)
	_cyl_p(self, 0.36 * sc, 0.36 * sc, 0.05 * sc, Vector3(abs_x, y + 0.96 * sc, cz), _mat(col.darkened(0.25), 0.85), Vector3.ZERO, false, 16)

func _chicken(abs_x: float, cz: float, col: Color, yaw: float = 0.0, sc: float = 1.0) -> void:
	var piv := Node3D.new()
	piv.position = Vector3(abs_x, 0, cz)
	piv.rotation.y = yaw
	add_child(piv)
	_sphere_p(piv, 0.19 * sc, Vector3(0, 0.36 * sc, 0), _mat(col, 0.95), Vector3(1.25, 0.9, 0.9), true)
	_sphere_p(piv, 0.11 * sc, Vector3(0.20 * sc, 0.55 * sc, 0), _mat(col, 0.95), Vector3(1.0, 1.0, 0.9), false)
	_box_p(piv, Vector3(0.10 * sc, 0.05 * sc, 0.05 * sc), Vector3(0.31 * sc, 0.53 * sc, 0), _mat(Color("#e8b030"), 0.7), false)
	_box_p(piv, Vector3(0.06 * sc, 0.09 * sc, 0.03 * sc), Vector3(0.21 * sc, 0.67 * sc, 0), _mat(Color("#c8402a"), 0.8), false)
	_box_p(piv, Vector3(0.05 * sc, 0.12 * sc, 0.02 * sc), Vector3(-0.22 * sc, 0.45 * sc, 0), _mat(col, 0.95), false, Vector3(0, 0, 0.5))
	for lz in [-0.06, 0.06]:
		_cyl_p(piv, 0.015 * sc, 0.015 * sc, 0.16 * sc, Vector3(0, 0.08 * sc, lz * sc), _mat(Color("#e8b030"), 0.8), Vector3.ZERO, false, 5)

func _specks(abs_x: float, y: float, cz: float, n: int, spread: float, col: Color, a: float, sz: float, t0: float, t1: float) -> void:
	var items := []
	for i in n:
		var ang := float(i) * 1.7
		var ox := cos(ang) * spread * (0.3 + 0.25 * float(i % 3))
		var oy := sin(ang * 1.3) * spread * 0.45 + float(i % 2) * 0.18
		var oz := sin(ang) * spread * 0.5
		var m := _halo_fx(Vector3(abs_x + ox, y + oy, cz + oz), Vector2(sz, sz), col, 0.0, "static", 1.0, 0.0)
		items.append({"m": m, "b": a})
	fx_vis.append({"items": items, "t0": t0, "t1": t1, "speed": 4.2, "phase": 0.3})

func _puffs(pts: Array, col: Color, a: float, t0: float, t1: float) -> void:
	var items := []
	for i in pts.size():
		var q: Array = pts[i]
		var m := _halo_fx(Vector3(float(q[0]), float(q[1]), float(q[2])), Vector2(float(q[3]), float(q[4])), col, 0.0, "static", 1.0, 0.0)
		items.append({"m": m, "b": a * (0.82 + 0.08 * float(i % 3))})
	fx_vis.append({"items": items, "t0": t0, "t1": t1, "speed": 2.4, "phase": 0.3})

func _flame(abs_x: float, base_y: float, cz: float, sc: float, parent: Node) -> void:
	_cyl_p(parent, 0.03 * sc, 0.24 * sc, 0.95 * sc, Vector3(abs_x, base_y + 0.46 * sc, cz), _mat(Color("#ff6a1e"), 0.5, Color("#ff7a22"), 2.2), Vector3.ZERO, false, 10)
	_cyl_p(parent, 0.02 * sc, 0.15 * sc, 0.62 * sc, Vector3(abs_x, base_y + 0.36 * sc, cz + 0.04), _mat(Color("#ffd24a"), 0.5, Color("#ffdf70"), 2.6), Vector3.ZERO, false, 8)

func _fx_node(node: Node3D, t0: float, t1: float) -> void:
	fx_vis.append({"items": [{"n": node}], "t0": t0, "t1": t1, "speed": 1.0, "phase": 0.0})

# ---------------------------------------------------------------- proplib painted sprites (the user's cartoon core bundle)
var _prop_texs := {}

func _prop_tex(name: String) -> Texture2D:
	if _prop_texs.has(name):
		return _prop_texs[name]
	var img := Image.new()
	var err := img.load("res://props/" + name + ".png")
	if err != OK:
		push_warning("prop sprite missing: " + name)
		return null
	img.generate_mipmaps()
	var tex := ImageTexture.create_from_image(img)
	_prop_texs[name] = tex
	return tex

func _sprite(abs_x: float, base_y: float, cz: float, height_m: float, name: String, flip: bool = false, parent: Node = null, mod: Color = Color(1, 1, 1, 1)) -> Sprite3D:
	var piv := Sprite3D.new()
	var tex := _prop_tex(name)
	if tex == null:
		return piv
	piv.texture = tex
	piv.pixel_size = height_m / float(tex.get_height())
	piv.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	piv.shaded = false
	piv.double_sided = true
	piv.alpha_cut = SpriteBase3D.ALPHA_CUT_DISABLED
	piv.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	piv.position = Vector3(abs_x, base_y + height_m * 0.5, cz)
	piv.flip_h = flip
	piv.modulate = mod
	(parent if parent != null else self).add_child(piv)
	return piv

func _motes(zx: float, n: int, x0: float, x1: float, y0: float, y1: float, z0: float, z1: float, col: Color, a: float, sz: float) -> void:
	for i in range(n):
		var px: float = zx + x0 + fmod(float(i) * 3.17 + 0.41, maxf(0.1, x1 - x0))
		var py: float = y0 + fmod(float(i) * 1.37 + 0.23, maxf(0.1, y1 - y0))
		var pz: float = z0 + fmod(float(i) * 2.71 + 0.13, maxf(0.1, z1 - z0))
		var m := _add_mat(glow_tex, Color(col.r, col.g, col.b, a), true, true)
		var q := QuadMesh.new()
		q.size = Vector2(sz, sz)
		q.material = m
		var mi := MeshInstance3D.new()
		mi.mesh = q
		mi.position = Vector3(px, py, pz)
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(mi)
		dust_nodes.append(mi)
		dust_meta.append([px, py, pz, float(i) * 1.3, 1.6 + 0.45 * float(i % 3)])

# ---------------------------------------------------------------- post pass: per-set grade + vignette (drawn over the 3D plate)
var _grade_rect: ColorRect
var _vig_rect: TextureRect

func _vig_tex() -> ImageTexture:
	var n := 256
	var img := Image.create(n, n, false, Image.FORMAT_RGBA8)
	for y in n:
		for x in n:
			var u := (float(x) + 0.5) / n * 2.0 - 1.0
			var v := (float(y) + 0.5) / n * 2.0 - 1.0
			var r := sqrt(u * u + v * v)
			var a := clampf((r - 0.58) / 0.78, 0.0, 1.0)
			a = a * a * (3.0 - 2.0 * a)
			img.set_pixel(x, y, Color(0.06, 0.04, 0.06, a))
	return ImageTexture.create_from_image(img)

func _build_post() -> void:
	var layer := CanvasLayer.new()
	layer.layer = 10
	add_child(layer)
	_grade_rect = ColorRect.new()
	_grade_rect.size = Vector2(1080, 1920)
	_grade_rect.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var gm := CanvasItemMaterial.new()
	gm.blend_mode = CanvasItemMaterial.BLEND_MODE_MUL
	_grade_rect.material = gm
	_grade_rect.color = Color(1, 1, 1, 1)
	layer.add_child(_grade_rect)
	_vig_rect = TextureRect.new()
	_vig_rect.texture = _vig_tex()
	_vig_rect.size = Vector2(1080, 1920)
	_vig_rect.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	_vig_rect.stretch_mode = TextureRect.STRETCH_SCALE
	_vig_rect.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_vig_rect.modulate = Color(1, 1, 1, 0.5)
	layer.add_child(_vig_rect)

func _apply_post(px: float) -> void:
	if _grade_rect == null:
		return
	var zone := int(round(px / 30.0)) * 30
	var tint := Color(1.0, 0.98, 0.95)
	var va := 0.5
	if zone == 240:
		tint = Color(1.0, 0.965, 0.90)
		va = 0.55
	elif zone == 270:
		tint = Color(0.97, 1.0, 0.97)
		va = 0.45
	elif zone == 300:
		tint = Color(1.0, 0.985, 0.93)
		va = 0.46
	elif zone == 330:
		tint = Color(1.0, 0.96, 0.88)
		va = 0.55
	elif zone == 360:
		tint = Color(0.955, 0.975, 1.0)
		va = 0.46
	elif zone == 390:
		tint = Color(1.0, 0.975, 0.93)
		va = 0.45
	elif zone == 420:
		tint = Color(1.0, 0.955, 0.88)
		va = 0.55
	elif zone == 450:
		tint = Color(1.0, 0.90, 0.82)
		va = 0.62
	_grade_rect.color = tint
	_vig_rect.modulate = Color(1, 1, 1, va)

func _folded_trousers(abs_x: float, y: float, cz: float, w: float, ry: float = 0.0) -> Node3D:
	var piv := Node3D.new()
	piv.position = Vector3(abs_x, y, cz)
	piv.rotation.y = ry
	add_child(piv)
	var cloth := _mat(Color("#3f5aa8"), 0.9)
	var dark := _mat(Color("#2c3f78"), 0.9)
	var brace := _mat(Color("#b08850"), 0.85)
	_box_p(piv, Vector3(w, 0.10, 0.62), Vector3(0, 0.16, 0), cloth, true)
	_box_p(piv, Vector3(w * 0.94, 0.07, 0.20), Vector3(0, 0.24, 0.22), dark, false)
	_box_p(piv, Vector3(w * 0.86, 0.05, 0.14), Vector3(0, 0.12, -0.24), dark, false)
	_box_p(piv, Vector3(0.07, 0.06, 0.5), Vector3(w * 0.3, 0.245, 0.02), brace, false)
	_box_p(piv, Vector3(0.07, 0.06, 0.5), Vector3(-w * 0.3, 0.245, 0.02), brace, false)
	return piv

func _cylinder_lid(abs_x: float, y: float, cz: float, r: float, h: float, mat: Material) -> void:
	_cyl_p(self, r, r, h, Vector3(abs_x, y + h * 0.5, cz), mat, Vector3.ZERO, false, 22)

func _hill(abs_x: float, cz: float, radius: float, height: float, col: Color) -> void:
	var mi := MeshInstance3D.new()
	var sm := SphereMesh.new()
	sm.radius = radius
	sm.height = radius * 2.0
	sm.radial_segments = 28
	sm.rings = 12
	mi.mesh = sm
	mi.material_override = _mat(col, 0.96)
	mi.position = Vector3(abs_x, -radius * 0.06, cz)
	mi.scale = Vector3(1.0, height / (radius * 2.0), 0.55)
	add_child(mi)

func _trousers_3d(abs_x: float, top_y: float, cz: float, sc: float) -> Node3D:
	var piv := Node3D.new()
	piv.position = Vector3(abs_x, top_y, cz)
	add_child(piv)
	var cloth := _mat(Color("#3f5aa8"), 0.9)
	var dark := _mat(Color("#2c3f78"), 0.9)
	var brace := _mat(Color("#b08850"), 0.85)
	_box_p(piv, Vector3(0.64 * sc, 0.14 * sc, 0.16 * sc), Vector3(0, -0.07 * sc, 0), dark, false)
	_box_p(piv, Vector3(0.58 * sc, 0.26 * sc, 0.15 * sc), Vector3(0, -0.26 * sc, 0), cloth, false)
	for lx in [-0.17, 0.17]:
		_box_p(piv, Vector3(0.25 * sc, 0.72 * sc, 0.14 * sc), Vector3(lx * sc, -0.74 * sc, 0), cloth, false)
		_box_p(piv, Vector3(0.27 * sc, 0.05 * sc, 0.15 * sc), Vector3(lx * sc, -1.11 * sc, 0), dark, false)
	for lx in [-0.22, 0.22]:
		_box_p(piv, Vector3(0.05 * sc, 0.34 * sc, 0.03), Vector3(lx * sc, -0.02 * sc, 0.09 * sc), brace, false)
	for lx in [-0.24, 0.24]:
		_sphere_p(piv, 0.022 * sc, Vector3(lx * sc, -0.26 * sc, 0.09 * sc), _mat(Color("#c9a24a"), 0.4), Vector3.ONE, false)
	return piv

# ---------------------------------------------------------------- zone 240: the parlour
func _build_zone_240() -> void:
	var zx := 240.0
	var PZ := ROOM_ZB + 0.06
	_room(zx, Color("#e3cfa8"), Color("#6b4a30"), Color("#4a3222"), Color("#a9855a"), Color("#8f6e46"))
	# wallpaper stripes + picture rail
	for px in [-4.2, -2.6, 0.0, 2.6, 4.2]:
		_box(Vector3(0.05, ROOM_H - 1.4, 0.02), Vector3(zx + px, 3.9, PZ), _mat(Color("#cdb689"), 0.92), false)
	_box(Vector3(ROOM_HX * 2.0, 0.07, 0.06), Vector3(zx, 4.62, PZ), _mat(Color("#7a5636"), 0.85), false)
	# ---- the stove wall (left): cast-iron range, chimney, fire glow, kettle
	_box(Vector3(1.9, 2.2, 1.1), Vector3(zx - 3.5, 1.10, -3.85), _mat(Color("#33343c"), 0.62, Color(0, 0, 0), 0.0, 0.35), true)
	_box(Vector3(2.02, 0.14, 1.22), Vector3(zx - 3.5, 2.24, -3.85), _mat(Color("#1e1f26"), 0.6), false)
	_box(Vector3(0.74, 0.46, 0.06), Vector3(zx - 3.5, 0.70, -3.28), _mat(Color("#ff7a2e"), 0.3, Color("#ff7a2e"), 2.4), false)
	_box(Vector3(0.90, 0.10, 0.08), Vector3(zx - 3.5, 0.42, -3.26), _mat(Color("#17171c"), 0.7), false)
	for gx in [-3.78, -3.50, -3.22]:
		_box(Vector3(0.05, 0.42, 0.05), Vector3(zx + gx, 0.70, -3.25), _mat(Color("#1e1f26"), 0.6), false)
	_halo_fx(Vector3(zx - 3.5, 0.70, -3.20), Vector2(1.9, 1.4), Color("#ff9a44"), 0.40, "pulse", 2.2, 0.4)
	_cyl_p(self, 0.20, 0.24, 1.6, Vector3(zx - 3.5, 3.5, -3.85), _mat(Color("#2a2a32"), 0.8), Vector3.ZERO, false, 12)
	_cyl_p(self, 0.22, 0.20, 0.18, Vector3(zx - 3.5, 4.36, -3.85), _mat(Color("#1e1f26"), 0.7), Vector3.ZERO, false, 12)
	_cyl_p(self, 0.13, 0.15, 0.22, Vector3(zx - 4.05, 2.40, -3.55), _mat(Color("#b8b2a2"), 0.35, Color(0, 0, 0), 0.0, 0.5), Vector3.ZERO, false, 14)
	_cyl_p(self, 0.03, 0.03, 0.34, Vector3(zx - 4.05, 2.26, -3.55), _mat(Color("#8a8a92"), 0.5), Vector3(0, 0, 0.9), false, 8)
	# shelf above the stove with jugs and plates
	_box(Vector3(1.7, 0.07, 0.34), Vector3(zx - 3.45, 3.25, -4.32), _mat(Color("#6b4a2e"), 0.85), true)
	for jx in [-3.95, -3.45, -2.95]:
		_cyl_p(self, 0.11, 0.14, 0.30, Vector3(zx + jx, 3.44, -4.30), _mat(Color("#c9d8dc"), 0.4), Vector3.ZERO, false, 12)
	for dxp in [-3.70, -3.20]:
		_disc(zx + dxp, 3.38, -4.16, 0.14, Color("#e8e2d0"), Color("#e8e2d0"), 0.10, 16)
	# firewood crate + coal scuttle + yarn basket
	_box(Vector3(1.2, 0.6, 0.7), Vector3(zx - 2.05, 0.30, -3.3), _mat(Color("#7a5a3a"), 0.9), true)
	for lx in [-0.34, 0.0, 0.34]:
		_cyl_p(self, 0.08, 0.08, 0.9, Vector3(zx - 2.05 + lx, 0.66, -3.3), _mat(Color("#5f4228"), 0.92), Vector3(0, 0, PI * 0.5), false, 8)
	_cyl_p(self, 0.27, 0.22, 0.42, Vector3(zx - 2.75, 0.21, -2.95), _mat(Color("#3a3a42"), 0.6, Color(0, 0, 0), 0.0, 0.4), Vector3.ZERO, true, 14)
	_box(Vector3(0.06, 0.05, 0.34), Vector3(zx - 2.75, 0.50, -2.77), _mat(Color("#22222a"), 0.7), false)
	_box(Vector3(0.5, 0.34, 0.42), Vector3(zx - 2.05, 0.17, -2.05), _mat(Color("#9a7a4a"), 0.92), true)
	_sphere_p(self, 0.15, Vector3(zx - 2.05, 0.40, -2.05), _mat(Color("#b8403a"), 0.95), Vector3.ONE, false)
	_sphere_p(self, 0.12, Vector3(zx - 1.88, 0.37, -1.94), _mat(Color("#e8c15a"), 0.95), Vector3.ONE, false)
	# ---- FAMILIE frame with a family portrait
	_panel(zx - 1.15, 4.94, 1.5, 1.1, Color("#3a2a1c"), Color("#c9a24a"), ROOM_ZB + 0.02, 0.045)
	_box(Vector3(1.16, 0.60, 0.03), Vector3(zx - 1.15, 4.76, ROOM_ZB + 0.11), _mat(Color("#8a7a5c"), 0.9), false)
	_sphere_p(self, 0.14, Vector3(zx - 1.42, 4.86, ROOM_ZB + 0.15), _mat(Color("#c9a26a"), 0.9), Vector3(1.0, 1.0, 0.25), false)
	_sphere_p(self, 0.13, Vector3(zx - 0.90, 4.84, ROOM_ZB + 0.15), _mat(Color("#c9a26a"), 0.9), Vector3(1.0, 1.0, 0.25), false)
	_sphere_p(self, 0.08, Vector3(zx - 1.15, 4.70, ROOM_ZB + 0.15), _mat(Color("#c9a26a"), 0.9), Vector3(1.0, 1.0, 0.25), false)
	_box(Vector3(0.30, 0.24, 0.03), Vector3(zx - 1.42, 4.64, ROOM_ZB + 0.14), _mat(Color("#3a3a4a"), 0.9), false)
	_box(Vector3(0.28, 0.24, 0.03), Vector3(zx - 0.90, 4.62, ROOM_ZB + 0.14), _mat(Color("#5a3a30"), 0.9), false)
	_label("FAMILIE", Vector3(zx - 1.15, 5.30, ROOM_ZB + 0.22), Color(0.92, 0.86, 0.70), 24, 0.0032, 3, Color("#1a1208"))
	# small picture left of it
	_picture(zx - 2.75, 3.95, 0.78, 0.98, Color("#6a7a6a"), Color("#c9a24a"))
	# ---- the dresser (right) with plates and jugs
	_box(Vector3(2.0, 2.1, 0.7), Vector3(zx + 4.15, 1.05, -3.95), _mat(Color("#8a5f3c"), 0.85), true)
	_box(Vector3(2.1, 0.12, 0.8), Vector3(zx + 4.15, 2.16, -3.95), _mat(Color("#5f4028"), 0.85), false)
	for sy in [2.42, 2.92]:
		_box(Vector3(1.7, 0.06, 0.34), Vector3(zx + 4.15, sy, -4.05), _mat(Color("#6b4a2e"), 0.85), true)
		for i in range(5):
			_disc(zx + 3.52 + float(i) * 0.31, sy + 0.22, ROOM_ZB + 0.24, 0.13, Color("#e8e2d0"), Color("#e8e2d0"), 0.12, 16)
	_cyl_p(self, 0.16, 0.18, 0.34, Vector3(zx + 3.55, 3.28, -4.10), _mat(Color("#c9d8dc"), 0.4), Vector3.ZERO, false, 14)
	_box(Vector3(1.4, 0.05, 0.05), Vector3(zx + 4.15, 1.72, -3.58), _mat(Color("#5f4028"), 0.85), false)
	_cyl_p(self, 0.05, 0.05, 0.10, Vector3(zx + 3.85, 1.66, -3.57), _mat(Color("#c9a24a"), 0.45), Vector3.ZERO, false, 10)
	_cyl_p(self, 0.05, 0.05, 0.10, Vector3(zx + 4.45, 1.66, -3.57), _mat(Color("#c9a24a"), 0.45), Vector3.ZERO, false, 10)
	# ---- the trousers on the peg (at 240.65): visible 0.0 - 2.75 s (thrown out of the window at 2.7 s)
	_box(Vector3(0.10, 0.10, 0.06), Vector3(zx + 0.65, 4.34, PZ - 0.02), _mat(Color("#2a1e14"), 0.7), false)
	_box(Vector3(0.62, 0.05, 0.03), Vector3(zx + 0.65, 4.30, ROOM_ZB + 0.12), _mat(Color("#2a1e14"), 0.7), false)
	var tr := _trousers_3d(zx + 0.65, 4.26, ROOM_ZB + 0.22, 1.2)
	_fx_node(tr, 0.0, 2.75)
	var smoke := _halo_fx(Vector3(zx + 0.65, 4.30, ROOM_ZB + 0.36), Vector2(1.7, 2.6), Color("#eef0f4"), 0.0, "static", 1.0, 0.0)
	fx_vis.append({"items": [{"m": smoke, "b": 0.24}], "t0": 0.42, "t1": 1.8, "speed": 1.7, "phase": 0.3})
	var flash1 := _halo_fx(Vector3(zx + 0.65, 3.75, ROOM_ZB + 0.30), Vector2(3.4, 3.4), Color("#fff0c8"), 0.0, "static", 1.0, 0.0)
	fx_vis.append({"items": [{"m": flash1, "b": 0.95}], "t0": 0.42, "t1": 0.95, "speed": 6.5, "phase": 0.4})
	var flash2 := _halo_fx(Vector3(zx + 0.65, 3.55, ROOM_ZB + 0.26), Vector2(5.0, 5.0), Color("#ffb050"), 0.0, "static", 1.0, 0.0)
	fx_vis.append({"items": [{"m": flash2, "b": 0.55}], "t0": 0.42, "t1": 0.80, "speed": 5.0, "phase": 0.9})
	# the window (right, at 242.25) with curtains and a sill plant
	_window(zx, zx + 2.25, 3.80, 1.5, 1.9, Color("#6b4a30"), Color("#cfe2e8"), Color("#8a3a30"))
	_pot_plant(zx + 2.25, 2.76, ROOM_ZB + 0.30, 0.55, Color("#4f8a44"))
	# the thrown trousers lying under the window from 2.75 s on
	var pile := _folded_trousers(zx + 2.55, 0.02, -3.35, 0.75, 0.5)
	_fx_node(pile, 2.75, 999.0)
	# ---- armchair + footstool (right, second pair of trousers draped over the back from 4.3 s)
	_box(Vector3(1.7, 0.5, 1.3), Vector3(zx + 1.9, 0.42, -1.05), _mat(Color("#8a3a30"), 0.92), true)
	_box(Vector3(1.7, 0.8, 0.4), Vector3(zx + 1.9, 0.85, -1.65), _mat(Color("#9a4438"), 0.92), true)
	for sx in [-0.78, 0.78]:
		_box(Vector3(0.22, 0.62, 1.3), Vector3(zx + 1.9 + sx, 0.78, -1.05), _mat(Color("#7c3229"), 0.92), true)
	_box(Vector3(0.8, 0.16, 0.55), Vector3(zx + 1.75, 0.26, -0.15), _mat(Color("#8a3a30"), 0.92), true)
	for fx in [-0.28, 0.28]:
		_box(Vector3(0.08, 0.20, 0.45), Vector3(zx + 1.75 + fx, 0.10, -0.15), _mat(Color("#5f2a24"), 0.92), true)
	var tr_chair := _trousers_3d(zx + 1.9, 1.36, -1.42, 0.62)
	_fx_node(tr_chair, 4.30, 999.0)
	# ---- the work table by the stove with the second pair of trousers (from 37.6 s)
	_table(zx, zx - 1.15, -2.05, 1.55, 0.85, Color("#6b4a30"))
	_cyl_p(self, 0.13, 0.16, 0.28, Vector3(zx - 1.72, 1.21, -2.28), _mat(Color("#c9a24a"), 0.4, Color(0, 0, 0), 0.0, 0.4), Vector3.ZERO, false, 14)
	_halo_fx(Vector3(zx - 1.72, 1.44, -2.28), Vector2(1.0, 1.0), Color("#ffcf80"), 0.24, "pulse", 1.6, 0.8)
	_sphere_p(self, 0.14, Vector3(zx - 0.62, 1.22, -1.95), _mat(Color("#d86a4a"), 0.95), Vector3(1.0, 0.8, 1.0), false)
	_cyl_p(self, 0.05, 0.08, 0.22, Vector3(zx - 0.62, 1.44, -1.95), _mat(Color("#c9d8dc"), 0.4), Vector3.ZERO, false, 10)
	var tr_tab := _folded_trousers(zx - 1.15, 1.06, -2.02, 0.95, 0.0)
	_fx_node(tr_tab, 39.40, 49.20)
	# the hidden oxidiser: glowing specks in the weave (39.5 - 49.3), a few rising wisps at 42.3 - 43.5
	_specks(zx - 1.15, 1.32, -2.00, 9, 0.42, Color("#ffe9a0"), 0.55, 0.30, 39.50, 49.30)
	_specks(zx - 1.15, 2.05, -2.00, 6, 0.36, Color("#ffc86a"), 0.50, 0.42, 42.30, 43.50)
	_specks(zx - 1.15, 2.30, -2.00, 4, 0.30, Color("#ff9a44"), 0.40, 0.55, 43.10, 44.30)
	# ---- the big bangs at 49.14 s: flash, fireball, smoke, flying cloth bits
	_specks(zx - 1.15, 1.55, -1.95, 8, 0.5, Color("#ffb050"), 0.75, 0.55, 46.99, 49.20)
	var boom1 := _halo_fx(Vector3(zx - 1.05, 2.0, -1.6), Vector2(7.0, 7.0), Color("#fff4d8"), 0.0, "static", 1.0, 0.0)
	fx_vis.append({"items": [{"m": boom1, "b": 1.0}], "t0": 49.14, "t1": 49.62, "speed": 8.0, "phase": 0.3})
	var boom2 := _halo_fx(Vector3(zx - 0.95, 2.1, -1.4), Vector2(9.5, 9.5), Color("#ff9a3c"), 0.0, "static", 1.0, 0.0)
	fx_vis.append({"items": [{"m": boom2, "b": 0.72}], "t0": 49.14, "t1": 49.85, "speed": 6.0, "phase": 0.9})
	_puffs([[zx - 1.25, 1.85, -1.35, 2.6, 2.8], [zx - 0.65, 1.95, -1.30, 2.8, 3.0], [zx - 1.05, 2.65, -1.25, 2.4, 2.5], [zx - 0.75, 1.25, -1.20, 2.2, 2.3]], Color("#ffb24a"), 0.92, 49.14, 49.80)
	_puffs([[zx - 1.15, 1.75, -1.30, 1.8, 1.9], [zx - 0.85, 2.20, -1.25, 1.7, 1.8], [zx - 1.0, 1.05, -1.20, 1.6, 1.5]], Color("#ffe890"), 0.90, 49.14, 49.70)
	_puffs([[zx - 1.0, 3.1, -1.2, 2.0, 2.0], [zx - 0.6, 3.7, -1.2, 2.4, 2.2], [zx - 1.2, 4.2, -1.2, 2.0, 2.0]], Color("#8a8a8c"), 0.55, 49.35, 50.5)
	var boom3 := _halo_fx(Vector3(zx - 0.7, 2.6, -1.2), Vector2(6.0, 5.0), Color("#c8c2ba"), 0.0, "static", 1.0, 0.0)
	fx_vis.append({"items": [{"m": boom3, "b": 0.5}], "t0": 49.24, "t1": 50.35, "speed": 3.2, "phase": 0.2})
	var bits := Node3D.new()
	add_child(bits)
	for bi in 9:
		var ang := float(bi) * 0.7
		var bx := zx - 1.0 + cos(ang) * (0.5 + 0.25 * float(bi % 4))
		var by := 1.4 + 0.35 * float(bi % 5)
		var bz := -1.8 + sin(ang) * 0.5
		_box_p(bits, Vector3(0.20, 0.12, 0.10), Vector3(bx, by, bz), _mat(Color("#3f5aa8") if bi % 2 == 0 else Color("#2c3f78"), 0.9), false, Vector3(ang, ang * 1.3, ang * 0.7))
	_fx_node(bits, 49.14, 50.05)
	# ---- rug (centre-right), side lamp moved to the table, extra props
	_box(Vector3(4.8, 0.03, 3.4), Vector3(zx + 0.8, 0.015, -1.45), _mat(Color("#7c2a28"), 0.95), false)
	_box(Vector3(4.2, 0.035, 2.8), Vector3(zx + 0.8, 0.02, -1.45), _mat(Color("#b08a3a"), 0.95), false)
	_box(Vector3(3.5, 0.045, 2.2), Vector3(zx + 0.8, 0.025, -1.45), _mat(Color("#6e2624"), 0.95), false)
	for fy in range(-6, 7):
		_box(Vector3(0.05, 0.02, 0.16), Vector3(zx - 1.62, 0.02, -1.45 + float(fy) * 0.28), _mat(Color("#d8c8a0"), 0.95), false)
		_box(Vector3(0.05, 0.02, 0.16), Vector3(zx + 3.22, 0.02, -1.45 + float(fy) * 0.28), _mat(Color("#d8c8a0"), 0.95), false)
	# clock (upper right)
	_disc(zx + 3.35, 4.98, ROOM_ZB + 0.10, 0.50, Color("#c9a24a"), Color(0, 0, 0), 0.0, 36)
	_disc(zx + 3.35, 4.98, ROOM_ZB + 0.15, 0.43, Color("#f2ead8"), Color(0, 0, 0), 0.0, 36)
	_box(Vector3(0.04, 0.26, 0.02), Vector3(zx + 3.35, 5.08, ROOM_ZB + 0.19), _mat(Color("#1e1610"), 0.6), false)
	_box(Vector3(0.21, 0.04, 0.02), Vector3(zx + 3.44, 4.98, ROOM_ZB + 0.19), _mat(Color("#1e1610"), 0.6), false)
	# hanging herbs from the beam + a potted fern in the corner + umbrella stand
	for hx in [-2.1, -1.75, 2.95]:
		_cyl_p(self, 0.012, 0.012, 0.4, Vector3(zx + hx, 5.95, -2.5), _mat(Color("#5a4a30"), 0.9), Vector3.ZERO, false, 5)
		_sphere_p(self, 0.17, Vector3(zx + hx, 5.68, -2.5), _mat(Color("#6a7a3a"), 0.95), Vector3(0.7, 1.25, 0.7), false)
	_sprite(zx + 4.75, 0.0, -0.75, 1.50, "potted_plant")
	_cyl_p(self, 0.16, 0.20, 0.62, Vector3(zx - 4.65, 0.31, -1.45), _mat(Color("#5a4a3a"), 0.9), Vector3.ZERO, true, 14)
	_cyl_p(self, 0.035, 0.045, 1.15, Vector3(zx - 4.62, 0.80, -1.42), _mat(Color("#2a2a30"), 0.8), Vector3(0, 0, 0.12), false, 8)
	# light: ceiling lamp + the fire, low ambient from the room itself
	_lamp_ceiling(zx, zx + 0.9, -1.4, Color("#ffd8a0"), 0.30)
	_omni(Vector3(zx + 0.9, 5.1, -1.3), Color("#ffd0a0"), 1.5, 13.0, 1.1)
	_omni(Vector3(zx - 3.5, 1.2, -3.2), Color("#ff8a3a"), 1.0, 6.0, 1.6)
	_floor_glow(Vector3(zx - 3.2, 0, -2.4), Vector2(4.0, 3.6), Color(1.0, 0.50, 0.18, 0.28))
	_floor_glow(Vector3(zx + 0.9, 0, -1.4), Vector2(7.0, 5.6), Color(1.0, 0.74, 0.44, 0.18))
	_floor_glow(Vector3(zx + 0.65, 0, -3.4), Vector2(2.6, 2.2), Color(0.95, 0.42, 0.26, 0.16))
	_motes(zx, 7, -4.0, 4.0, 1.6, 4.6, -3.0, 0.8, Color("#ffe8c0"), 0.30, 0.10)

# ---------------------------------------------------------------- zone 270: the wash line yard
func _build_zone_270() -> void:
	var zx := 270.0
	# sky wall + rolling hills + clouds + sun
	_sky_wall(zx, 46.0, 100.0, 46.0, -24.0, Color("#8fbcd2"), Color("#b4d6e0"), Color("#e2eedf"), 16.0, 5.0)
	_cloud(zx - 7.0, 19.0, -23.0, 7.0)
	_cloud(zx + 8.0, 21.5, -23.2, 6.0)
	_sun(zx + 11.0, 13.5, -23.4, 1.15, Color("#fff4d0"), Color("#fff0c8"), 0.45)
	_cloud(zx - 12.0, 12.0, -22.0, 5.0)
	_cloud(zx - 2.0, 14.2, -22.5, 6.0)
	_cloud(zx + 9.0, 12.6, -22.2, 4.4)
	_cloud(zx + 17.0, 15.0, -22.6, 4.0, Color("#f2f6f4"))
	_hill(zx - 16.0, -20.0, 14.0, 8.2, Color("#5f8a52"))
	_hill(zx - 2.0, -21.0, 16.0, 9.4, Color("#67955a"))
	_hill(zx + 13.0, -20.0, 13.0, 7.6, Color("#5b854e"))
	_hill(zx - 9.0, -15.5, 11.0, 6.0, Color("#6f9a60"))
	_hill(zx + 6.0, -15.0, 12.0, 6.6, Color("#74a065"))
	# tree belt along the near hill line
	for tx in range(-13, 14, 2):
		var th := 2.6 + float((tx % 3 + 3) % 3) * 0.55
		_cyl_p(self, 0.14, 0.55, th * 0.42, Vector3(zx + float(tx), th * 0.21, -9.2), _mat(Color("#5b4a30"), 0.95), Vector3.ZERO, false, 8)
		_sphere_p(self, th * 0.55, Vector3(zx + float(tx), th * 0.72, -9.2), _mat(Color("#4e7a3e"), 0.95), Vector3(1.0, 0.85, 0.8), false)
	# grass ground + dirt path + stepping stones
	_box(Vector3(48.0, 0.06, 40.0), Vector3(zx, -0.03, 4.0), _mat(Color("#7d8c4c"), 0.95), false)
	var path := _tile_tex(Color("#8a6e48"), Color("#6b5236"), Color("#9c7e54"), 10, 10)
	var pm := StandardMaterial3D.new()
	pm.albedo_texture = path
	pm.albedo_color = Color("#c9b48a")
	pm.roughness = 0.95
	pm.uv1_scale = Vector3(2.5, 4.0, 1)
	var pmi := MeshInstance3D.new()
	var pmp := PlaneMesh.new()
	pmp.size = Vector2(6.5, 30.0)
	pmi.mesh = pmp
	pmi.material_override = pm
	pmi.position = Vector3(zx, 0.02, 1.0)
	add_child(pmi)
	for si in 10:
		_disc(zx - 0.8 + fmod(float(si) * 1.7, 1.9), 0.045, 1.7 - float(si) * 0.52, 0.30 + 0.05 * float(si % 2), Color("#b8b0a0"), Color(0, 0, 0), 0.0, 12)
	# farmhouse left + shed right (both read at the frame edges)
	_box(Vector3(7.0, 5.6, 6.0), Vector3(zx - 8.6, 2.8, -8.2), _mat(Color("#d3bc96"), 0.95), true)
	_box(Vector3(7.8, 0.34, 6.8), Vector3(zx - 8.6, 5.7, -8.2), _mat(Color("#6b4a33"), 0.92), true)
	_box(Vector3(0.5, 1.5, 0.5), Vector3(zx - 10.2, 6.5, -8.6), _mat(Color("#8a6a50"), 0.9), true)
	_halo_fx(Vector3(zx - 10.2, 7.7, -8.6), Vector2(2.4, 2.8), Color("#e8e4dc"), 0.22, "pulse", 0.9, 0.2)
	for wx in [-10.4, -8.6, -6.8]:
		_box(Vector3(0.95, 1.15, 0.05), Vector3(zx + wx, 3.6, -5.18), _mat(Color("#cfe4ea"), 0.2, Color("#cfe4ea"), 0.7), false)
	_box(Vector3(0.95, 2.0, 0.06), Vector3(zx - 8.6, 1.0, -5.17), _mat(Color("#7a5030"), 0.9), false)
	_box(Vector3(1.0, 0.35, 0.9), Vector3(zx - 8.6, 1.85, -5.5), _mat(Color("#c9b06a"), 0.9), false)
	_box(Vector3(3.6, 3.6, 3.0), Vector3(zx + 7.4, 1.8, -7.6), _mat(Color("#a8946c"), 0.95), true)
	_box(Vector3(4.2, 0.26, 3.6), Vector3(zx + 7.4, 3.9, -7.6), _mat(Color("#5a4a3a"), 0.95), true)
	_box(Vector3(1.2, 2.1, 0.06), Vector3(zx + 7.4, 1.05, -6.08), _mat(Color("#6b4a33"), 0.9), false)
	# ---- wash line: poles close to the camera, rope, clothes
	var lx0 := zx - 3.9
	var lx1 := zx + 3.7
	var line_z := -1.9
	for px in [lx0, lx1]:
		_cyl_p(self, 0.085, 0.105, 3.4, Vector3(px, 1.70, line_z), _mat(Color("#6b4a33"), 0.9), Vector3.ZERO, false, 10)
		_box(Vector3(0.72, 0.09, 0.09), Vector3(px, 3.38, line_z), _mat(Color("#6b4a33"), 0.9), false)
	_segment(Vector3(lx0, 3.32, line_z), Vector3(lx1, 3.32, line_z), 0.014, _mat(Color("#8a7a5a"), 0.9), false)
	# the smoking trousers (hero object at 267.9), shirt, yellow cloth, sheet, red cloth
	var tr2 := _trousers_3d(zx - 2.1, 3.26, line_z + 0.12, 1.15)
	_shirt_prop(zx - 1.05, 3.26, line_z + 0.12, 0.95)
	_cloth_panel(zx - 0.15, 3.26, line_z + 0.12, 0.7, 0.55, Color("#e8c15a"))
	_cloth_panel(zx + 1.0, 3.26, line_z + 0.12, 1.15, 1.95, Color("#f4f0e2"))
	_cloth_panel(zx + 2.35, 3.26, line_z + 0.12, 0.85, 1.15, Color("#b8403a"))
	for gx in [-2.1, -1.05, -0.15, 1.0, 2.35]:
		_box(Vector3(0.05, 0.18, 0.05), Vector3(zx + gx, 3.24, line_z + 0.08), _mat(Color("#c9b48a"), 0.8), false)
	_puffs([[zx - 2.05, 2.85, line_z + 0.14, 1.25, 1.35], [zx - 2.22, 3.40, line_z + 0.14, 1.35, 1.45], [zx - 1.92, 3.95, line_z + 0.14, 1.15, 1.25], [zx - 2.12, 4.50, line_z + 0.14, 0.95, 1.05], [zx - 1.85, 5.00, line_z + 0.14, 0.75, 0.85]], Color("#c2c8d2"), 0.72, 10.38, 13.45)
	# steam when the spray water dries off (37.65 - 39.5): brighter white puffs
	_puffs([[zx - 2.05, 2.95, line_z + 0.14, 1.35, 1.45], [zx - 2.26, 3.55, line_z + 0.14, 1.30, 1.40], [zx - 1.88, 4.15, line_z + 0.14, 1.15, 1.25], [zx - 2.10, 4.72, line_z + 0.14, 0.95, 1.05], [zx - 1.88, 5.25, line_z + 0.14, 0.78, 0.88]], Color("#ffffff"), 0.80, 37.65, 39.55)
	_puffs([[zx - 2.05, 2.65, line_z + 0.14, 1.1, 1.0], [zx - 1.82, 3.15, line_z + 0.14, 0.9, 0.95]], Color("#fff0d0"), 0.55, 37.70, 39.55)
	# laundry tub, basket, chopping block + axe, bucket, barrel, wheelbarrow
	_cyl_p(self, 0.55, 0.46, 0.62, Vector3(zx - 2.9, 0.32, 0.6), _mat(Color("#8a8a92"), 0.55), Vector3.ZERO, true, 18)
	_cyl_p(self, 0.50, 0.50, 0.05, Vector3(zx - 2.9, 0.56, 0.6), _mat(Color("#c9d8e0"), 0.2, Color(0, 0, 0), 0.0, 0.2), Vector3.ZERO, false, 18)
	_box(Vector3(1.15, 0.62, 1.1), Vector3(zx + 1.4, 0.31, 0.5), _mat(Color("#9a7a4a"), 0.9), true)
	_box(Vector3(0.9, 0.22, 0.8), Vector3(zx + 1.4, 0.73, 0.5), _mat(Color("#e8e2d4"), 0.95), true)
	_box(Vector3(0.6, 0.14, 0.5), Vector3(zx + 1.45, 0.90, 0.45), _mat(Color("#5f74a8"), 0.9), false)
	_cyl_p(self, 0.44, 0.44, 0.72, Vector3(zx + 2.9, 0.36, 0.9), _mat(Color("#6b4a33"), 0.9), Vector3.ZERO, true, 14)
	_cyl_p(self, 0.60, 0.60, 0.05, Vector3(zx + 2.9, 0.74, 0.9), _mat(Color("#8a6a48"), 0.9), Vector3.ZERO, false, 16)
	_box(Vector3(0.07, 0.70, 0.07), Vector3(zx + 3.25, 1.05, 0.85), _mat(Color("#8a6a44"), 0.9), false, Vector3(0, 0, -0.75))
	_box(Vector3(0.24, 0.16, 0.06), Vector3(zx + 3.52, 1.32, 0.85), _mat(Color("#7a8088"), 0.5, Color(0, 0, 0), 0.0, 0.4), false, Vector3(0, 0, -0.4))
	_cyl_p(self, 0.30, 0.24, 0.62, Vector3(zx - 1.2, 0.31, 1.4), _mat(Color("#9a9aa2"), 0.6), Vector3.ZERO, true, 16)
	_barrel(zx + 1.75, 1.15, 0.85, Color("#7a5a3a"))
	_sprite(zx + 3.75, 0.0, 1.25, 0.92, "wheelbarrow")
	# well (right, behind the line)
	_cyl_p(self, 0.78, 0.82, 1.0, Vector3(zx + 3.35, 0.5, -3.0), _mat(Color("#8a8a84"), 0.9), Vector3.ZERO, true, 18)
	_cyl_p(self, 0.68, 0.68, 0.06, Vector3(zx + 3.35, 0.99, -3.0), _mat(Color("#3a4a52"), 0.3), Vector3.ZERO, false, 18)
	for wx in [2.95, 3.75]:
		_box(Vector3(0.10, 1.9, 0.10), Vector3(zx + wx, 1.45, -3.0), _mat(Color("#6b4a33"), 0.9), false)
	_box(Vector3(1.25, 0.12, 1.0), Vector3(zx + 3.35, 2.45, -3.0), _mat(Color("#7a5030"), 0.9), false, Vector3(0, 0, 0.0))
	_cyl_p(self, 0.07, 0.07, 1.05, Vector3(zx + 3.35, 2.18, -3.0), _mat(Color("#6b4a33"), 0.9), Vector3(0, 0, PI * 0.5), false, 8)
	_cyl_p(self, 0.17, 0.14, 0.24, Vector3(zx + 3.35, 1.72, -2.85), _mat(Color("#8a8a92"), 0.6), Vector3.ZERO, false, 10)
	# fence + gate across the middle distance
	for fx in range(-12, 13, 2):
		_cyl_p(self, 0.045, 0.055, 1.05, Vector3(zx + float(fx), 0.52, -3.6), _mat(Color("#8a7a5a"), 0.9), Vector3.ZERO, false, 6)
	_box(Vector3(26.0, 0.05, 0.05), Vector3(zx, 0.88, -3.6), _mat(Color("#8a7a5a"), 0.9), false)
	_box(Vector3(26.0, 0.05, 0.05), Vector3(zx, 0.58, -3.6), _mat(Color("#8a7a5a"), 0.9), false)
	for gpx in [-0.85, 0.85]:
		_box(Vector3(0.14, 1.5, 0.14), Vector3(zx + gpx, 0.75, -3.62), _mat(Color("#6b4a33"), 0.9), false)
	for grx in [0.35, 0.7, 1.05]:
		_box(Vector3(1.5, 0.06, 0.05), Vector3(zx, grx, -3.68), _mat(Color("#9a8a6a"), 0.9), false)
	# trees left & right
	_sprite(zx - 5.6, 0.0, -3.9, 6.9, "oak")
	_sprite(zx + 5.3, 0.0, -3.5, 6.7, "willow")
	_sprite(zx + 8.1, 0.0, -5.7, 6.3, "maple")
	_sprite(zx - 8.6, 0.0, -6.2, 5.9, "birch", true)
	# bushes + coop + sacks along the fence
	_sprite(zx - 3.45, 0.0, -3.20, 1.30, "bush_round")
	_sprite(zx - 0.55, 0.0, -3.10, 0.95, "bush_flowering")
	_sprite(zx + 0.35, 0.0, -3.25, 1.35, "bush_hedge")
	_sprite(zx - 2.35, 0.0, -2.85, 0.86, "bush_wide")
	_sprite(zx + 1.78, 0.0, -3.00, 1.55, "chicken_coop")
	_sprite(zx - 2.55, 0.0, -3.35, 1.00, "feed_sacks")
	_sprite(zx + 4.15, 0.0, -2.75, 1.65, "rake_shovel")
	for fi in 16:
		_flower_dot(zx - 4.6 + float(fi) * 0.62 + 0.1 * float(fi % 3), 0.0, -2.55 - 0.12 * float(fi % 2),
			[Color("#e04438"), Color("#f4e8a0"), Color("#e88a2a"), Color("#d860a0")][fi % 4], 0.85 + 0.2 * float(fi % 3))
	# chickens
	_chicken(zx - 0.6, 0.9, Color("#f2ece0"), 0.7, 1.0)
	_chicken(zx + 0.9, 1.5, Color("#b06a3a"), -0.5, 0.9)
	_chicken(zx + 0.2, 0.2, Color("#f2ece0"), 1.9, 0.8)
	# grass tufts
	_grass_tufts(zx, 46, -5.0, 4.6, -1.4, 1.8, Color("#6a8a44"), 0.30)
	# morning light
	_omni(Vector3(zx - 2.0, 9.5, 6.0), Color("#fff0d2"), 1.7, 34.0, 0.9)
	_omni(Vector3(zx + 3.0, 3.0, -1.0), Color("#fff4dc"), 0.45, 12.0, 1.3)
	_floor_glow(Vector3(zx, 0, 0.4), Vector2(18.0, 12.0), Color(1.0, 0.94, 0.74, 0.14))
	_motes(zx, 8, -4.0, 4.0, 1.5, 4.8, -2.0, 2.0, Color("#fff6dc"), 0.32, 0.11)

func _shirt_prop(abs_x: float, top_y: float, cz: float, sc: float) -> Node3D:
	var piv := Node3D.new()
	piv.position = Vector3(abs_x, top_y, cz)
	add_child(piv)
	var c := _mat(Color("#d86a4a"), 0.9)
	var d := _mat(Color("#a84a34"), 0.9)
	_box_p(piv, Vector3(0.66 * sc, 0.78 * sc, 0.14 * sc), Vector3(0, -0.42 * sc, 0), c, false)
	_box_p(piv, Vector3(0.30 * sc, 0.26 * sc, 0.12 * sc), Vector3(-0.44 * sc, -0.22 * sc, 0), d, false)
	_box_p(piv, Vector3(0.30 * sc, 0.26 * sc, 0.12 * sc), Vector3(0.44 * sc, -0.22 * sc, 0), d, false)
	_box_p(piv, Vector3(0.22 * sc, 0.10 * sc, 0.03), Vector3(0, -0.10 * sc, 0.08 * sc), _mat(Color("#f2ecdc"), 0.9), false)
	return piv

func _cloth_panel(abs_x: float, top_y: float, cz: float, w: float, h: float, col: Color) -> MeshInstance3D:
	var q := QuadMesh.new()
	q.size = Vector2(w, h)
	var m := StandardMaterial3D.new()
	m.albedo_color = col
	m.roughness = 0.95
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	q.material = m
	var mi := MeshInstance3D.new()
	mi.mesh = q
	mi.position = Vector3(abs_x, top_y - h * 0.5, cz)
	add_child(mi)
	return mi

# ---------------------------------------------------------------- zone 300: ragwort pasture
func _build_zone_300() -> void:
	var zx := 300.0
	_sky_wall(zx, 46.0, 100.0, 46.0, -24.0, Color("#8fbcd2"), Color("#b6d8e2"), Color("#e4f0e2"), 16.0, 5.0)
	_cloud(zx - 6.0, 19.5, -23.0, 7.2)
	_cloud(zx + 7.0, 22.0, -23.2, 6.2)
	_sun(zx - 3.0, 13.0, -23.4, 1.3, Color("#fff6d8"), Color("#fff2c8"), 0.5)
	_cloud(zx - 14.0, 12.4, -22.4, 5.2)
	_cloud(zx - 4.0, 14.6, -22.8, 6.4)
	_cloud(zx + 7.0, 12.8, -22.4, 4.6)
	_cloud(zx + 15.0, 15.2, -22.8, 4.0, Color("#f2f6f4"))
	_hill(zx - 17.0, -20.0, 15.0, 8.6, Color("#5b8750"))
	_hill(zx - 1.0, -21.0, 17.0, 9.8, Color("#67955a"))
	_hill(zx + 14.0, -20.0, 14.0, 8.0, Color("#57824c"))
	_hill(zx - 8.0, -15.0, 12.0, 6.4, Color("#6f9a60"))
	_hill(zx + 8.0, -15.5, 12.0, 6.8, Color("#74a065"))
	# painted tree line on the hill (proplib sprites)
	var tlist := [["oak", -12.8, -11.0, 6.2], ["birch", -10.2, -11.4, 5.8], ["maple", -7.4, -11.0, 6.4], ["oak", -4.6, -11.6, 5.6], ["birch", -1.8, -11.2, 6.0], ["willow", 1.2, -11.4, 5.8], ["maple", 4.2, -11.0, 6.2], ["oak", 7.4, -11.6, 6.6], ["birch", 10.4, -11.0, 5.8], ["maple", 13.2, -11.5, 6.2], ["willow", 16.0, -11.0, 5.6]]
	for i in range(tlist.size()):
		var tr: Array = tlist[i]
		_sprite(zx + float(tr[1]), 0.0, float(tr[2]), float(tr[3]), str(tr[0]), i % 2 == 0)
	_box(Vector3(52.0, 0.06, 44.0), Vector3(zx, -0.03, 6.0), _mat(Color("#7f8f50"), 0.95), false)
	# soft pasture mounds
	for m in [[-6.0, -6.5, 5.0], [5.5, -7.2, 4.2], [-1.5, -9.0, 5.6], [10.0, -8.5, 4.0]]:
		_cyl_p(self, 0.1, float(m[2]), 1.6, Vector3(zx + float(m[0]), 0.6, float(m[1])), _mat(Color("#71854a"), 0.95), Vector3.ZERO, false, 3)
	# fence line + field gate
	_fence(zx, -10.0, 10.0, -4.4, 1.0, Color("#8a7a5a"), 2.0)
	for gpx in [-0.8, 0.8]:
		_box(Vector3(0.13, 1.35, 0.13), Vector3(zx + gpx, 0.68, -4.42), _mat(Color("#6b4a33"), 0.9), false)
	for grx in [0.3, 0.62, 0.94]:
		_box(Vector3(1.4, 0.06, 0.05), Vector3(zx, grx, -4.48), _mat(Color("#9a8a6a"), 0.9), false)
	# farmhouse far left + barn right
	_box(Vector3(5.4, 3.6, 4.2), Vector3(zx - 12.5, 1.8, -7.6), _mat(Color("#d3bc96"), 0.95), true)
	_box(Vector3(6.0, 0.34, 4.8), Vector3(zx - 12.5, 3.8, -7.6), _mat(Color("#6b4a33"), 0.92), true)
	for fx in [-13.8, -12.5, -11.2]:
		_box(Vector3(0.8, 0.9, 0.05), Vector3(zx + fx, 2.2, -5.48), _mat(Color("#cfe4ea"), 0.2, Color("#cfe4ea"), 0.7), false)
	_box(Vector3(3.2, 2.6, 3.0), Vector3(zx + 12.6, 1.3, -9.0), _mat(Color("#a8946c"), 0.95), true)
	_box(Vector3(3.8, 0.26, 3.4), Vector3(zx + 12.6, 2.75, -9.0), _mat(Color("#5a4a3a"), 0.95), true)
	# hay bales and a water trough
	for hb in [[6.4, -2.6], [8.2, -2.9], [7.3, -3.5]]:
		_box(Vector3(1.25, 0.95, 1.05), Vector3(zx + float(hb[0]), 0.48, float(hb[1])), _mat(Color("#c9b06a"), 0.95), true)
		_box(Vector3(1.29, 0.08, 1.09), Vector3(zx + float(hb[0]), 0.90, float(hb[1])), _mat(Color("#a88a50"), 0.95), false)
	_box(Vector3(2.2, 0.42, 0.7), Vector3(zx - 7.4, 0.21, -2.4), _mat(Color("#5a5a58"), 0.9), true)
	_box(Vector3(2.0, 0.05, 0.5), Vector3(zx - 7.4, 0.40, -2.4), _mat(Color("#8ab0bc"), 0.2, Color(0, 0, 0), 0.0, 0.2), false)
	# rocks + grass + wildflowers
	for rk in [[-5.8, -0.6, 0.45], [-6.6, 0.4, 0.3], [4.4, 0.8, 0.5], [5.3, 1.7, 0.32], [-2.8, -2.6, 0.4], [3.2, -1.8, 0.36], [-8.2, 1.4, 0.5]]:
		_sphere_p(self, float(rk[2]), Vector3(zx + float(rk[0]), float(rk[2]) * 0.35, float(rk[1])), _mat(Color("#9a9688"), 0.95), Vector3(1.3, 0.62, 1.0), true)
	_grass_tufts(zx, 60, -9.0, 9.0, -3.8, 2.6, Color("#6a8f44"), 0.36)
	# painted hay, bushes and the hero ragwort bushes (proplib sprites, visible in every shot of the pasture)
	_sprite(zx + 5.6, 0.0, -2.6, 1.35, "hay_bale")
	_sprite(zx + 6.6, 0.0, -3.05, 1.25, "hay_bale", true)
	_sprite(zx - 6.2, 0.0, -4.1, 1.35, "bush_flowering")
	_sprite(zx + 3.9, 0.0, -4.0, 1.30, "bush_round")
	_sprite(zx - 3.6, 0.0, -4.2, 0.95, "bush_wide")
	_sprite(zx - 0.50, 0.0, 2.02, 1.20, "gorse_bush")
	_sprite(zx - 1.10, 0.0, 2.32, 1.05, "gorse_bush", true)
	_sprite(zx + 0.38, 0.0, 1.84, 1.08, "gorse_bush", true)
	_sprite(zx + 1.55, 0.0, 2.14, 1.15, "gorse_bush")
	_sprite(zx - 2.45, 0.0, 2.06, 1.10, "gorse_bush")
	_sprite(zx + 3.15, 0.0, 1.70, 0.98, "gorse_bush", true)
	_sprite(zx - 1.45, 0.0, 1.60, 0.42, "weeds_dandelions")
	_sprite(zx + 0.95, 0.0, 1.52, 0.40, "wildflowers")
	_sprite(zx - 3.40, 0.0, 1.30, 0.42, "wildflowers", true)
	_sprite(zx + 2.60, 0.0, 1.10, 0.40, "weeds_dandelions", true)
	for fi in 22:
		_flower_dot(zx - 9.0 + float(fi) * 0.82 + 0.3 * float(fi % 3), 0.0, -2.0 + 0.36 * float(fi % 7), [Color("#f4f0e0"), Color("#e8d0e0"), Color("#e04438")][fi % 3], 0.8)
	# ---- ragwort: TWO generations (the first vanishes at 51.55 s, the second takes over for the ending)
	var g1 := Node3D.new()
	add_child(g1)
	for i in range(150):
		var gx := -13.0 + fmod(float(i) * 5.17, 26.0)
		var gz := -3.6 + fmod(float(i) * 3.71, 9.2)
		var sc := 0.8 + 0.45 * absf(sin(float(i) * 1.13))
		_ragwort(zx + gx, 0.0, gz, sc, g1)
	_fx_node(g1, 0.0, 51.55)
	# second generation (51.55 s -> end): fewer behind, rich around the camera axis and the hero spot
	var g2 := Node3D.new()
	add_child(g2)
	for i in range(70):
		var gx2 := -4.6 + fmod(float(i) * 3.17, 9.2)
		var gz2 := -3.4 + fmod(float(i) * 2.61, 6.4)
		var sc2 := 0.85 + 0.4 * absf(sin(float(i) * 1.7))
		_ragwort(zx + gx2, 0.0, gz2, sc2, g2)
	for s in [[-1.6, 1.5, 1.5], [1.1, 1.6, 1.6], [2.4, 1.2, 1.3], [-2.6, 1.0, 1.2], [0.4, 0.5, 1.2]]:
		_ragwort(zx + float(s[0]), 0.0, float(s[1]), float(s[2]), g2)
	_fx_node(g2, 51.55, 999.0)
	# trousers left behind in the grass after the farmer runs off (49.9 - 51.7 s)
	var tr_left := _folded_trousers(zx - 0.35, 0.02, 2.1, 0.78, 0.35)
	_fx_node(tr_left, 49.88, 51.7)
	# fire on farmer_a at 7.3 s (set at x 300.85, z 0.5): flames around his legs + glow behind + smoke puffs above
	var firegrp := Node3D.new()
	add_child(firegrp)
	_flame(301.55, 0.10, 0.30, 2.30, firegrp)
	_flame(301.32, 0.10, 0.36, 1.85, firegrp)
	_flame(300.15, 0.10, 0.32, 1.75, firegrp)
	_flame(299.92, 0.10, 0.26, 1.35, firegrp)
	_fx_node(firegrp, 7.05, 8.58)
	var fire0 := _halo_fx(Vector3(300.85, 1.75, 0.30), Vector2(3.8, 4.2), Color("#ff8a34"), 0.0, "static", 1.0, 0.0)
	fx_vis.append({"items": [{"m": fire0, "b": 0.42}], "t0": 7.05, "t1": 8.55, "speed": 6.0, "phase": 0.2})
	var fireg := _halo_fx(Vector3(300.85, 0.22, 0.62), Vector2(3.6, 1.3), Color("#ffb050"), 0.0, "static", 1.0, 0.0)
	fx_vis.append({"items": [{"m": fireg, "b": 0.85}], "t0": 7.05, "t1": 8.55, "speed": 7.0, "phase": 0.5})
	_puffs([[300.85, 3.45, 0.30, 1.25, 1.25], [300.65, 4.05, 0.30, 1.40, 1.40], [300.95, 4.65, 0.30, 1.15, 1.20], [300.70, 5.25, 0.30, 0.9, 0.95]], Color("#7f8a9c"), 0.80, 7.15, 8.75)
	# cows grazing in the middle distance
	_cow_3d(zx - 4.4, -1.4, 0.5)
	_cow_3d(zx + 5.2, -2.2, 0.2)
	_cow_3d(zx + 1.2, -3.0, -0.3)
	_cow_3d(zx + 8.6, -4.6, 0.8)
	# low warm sun + haze
	_omni(Vector3(zx - 4.0, 8.0, -12.0), Color("#ffd8a8"), 2.0, 34.0, 0.9)
	_omni(Vector3(zx + 3.0, 2.4, 3.0), Color("#fff0d0"), 0.55, 16.0, 1.4)
	_floor_glow(Vector3(zx, 0, 0.6), Vector2(26.0, 16.0), Color(1.0, 0.92, 0.58, 0.13))
	_motes(zx, 10, -3.5, 3.5, 1.2, 4.5, -1.0, 2.4, Color("#fff8d8"), 0.32, 0.11)

func _ragwort(abs_x: float, y: float, cz: float, sc: float, parent: Node = null) -> Node3D:
	var par: Node = parent if parent != null else self
	var piv := Node3D.new()
	par.add_child(piv)
	var sm := _mat(Color("#5a8a3a"), 0.9)
	_cyl_p(piv, 0.014 * sc, 0.016 * sc, 0.78 * sc, Vector3(abs_x, y + 0.39 * sc, cz), sm, Vector3.ZERO, false, 5)
	_cyl_p(piv, 0.30 * sc, 0.30 * sc, 0.024, Vector3(abs_x, y + 0.84 * sc, cz), _mat(Color("#e8b21e"), 0.7, Color("#f2c020"), 0.06), Vector3(PI * 0.5, 0, 0), false, 16)
	for a in [0.0, 0.9, 1.8, 2.7, 3.6, 4.5, 5.4]:
		_sphere_p(piv, 0.085 * sc, Vector3(abs_x + cos(a) * 0.19 * sc, y + 0.82 * sc, cz + sin(a) * 0.15 * sc), _mat(Color("#f7c62a"), 0.8), Vector3(1.0, 0.45, 1.0), false)
	_sphere_p(piv, 0.07 * sc, Vector3(abs_x, y + 0.90 * sc, cz), _mat(Color("#ffe070"), 0.8), Vector3(1.0, 0.5, 1.0), false)
	_box_p(piv, Vector3(0.26 * sc, 0.02, 0.09 * sc), Vector3(abs_x + 0.13 * sc, y + 0.34 * sc, cz), sm, false, Vector3(0, 0, 0.6))
	_box_p(piv, Vector3(0.20 * sc, 0.02, 0.08 * sc), Vector3(abs_x - 0.11 * sc, y + 0.22 * sc, cz), sm, false, Vector3(0, 0, -0.6))
	return piv

func _cow_3d(abs_x: float, cz: float, yaw: float) -> void:
	var piv := Node3D.new()
	piv.position = Vector3(abs_x, 0, cz)
	piv.rotation.y = yaw
	add_child(piv)
	var body := _mat(Color("#f2ece0"), 0.85)
	var dark := _mat(Color("#3a3230"), 0.85)
	_box_p(piv, Vector3(2.1, 1.15, 0.95), Vector3(0, 1.32, 0), body, true)
	_box_p(piv, Vector3(0.68, 0.68, 0.68), Vector3(1.16, 1.58, 0), body, true)
	_box_p(piv, Vector3(0.46, 0.34, 0.38), Vector3(1.56, 1.38, 0), _mat(Color("#e0b8b8"), 0.8), false)
	for lx in [-0.78, 0.78]:
		for lz in [-0.30, 0.30]:
			_cyl_p(piv, 0.10, 0.10, 1.25, Vector3(lx, 0.62, lz), dark, Vector3.ZERO, true, 8)
	_box_p(piv, Vector3(0.56, 0.28, 0.18), Vector3(-1.12, 1.56, 0), dark, false)
	for hx in [0.94, 1.10]:
		_cyl_p(piv, 0.03, 0.03, 0.24, Vector3(hx, 1.96, 0.22), _mat(Color("#e8e2d4"), 0.8), Vector3(0, 0, 0.3), false, 6)
	for p in [[-0.5, 1.40], [0.3, 1.15], [0.72, 1.50], [-0.95, 1.55]]:
		_box_p(piv, Vector3(0.56, 0.42, 0.02), Vector3(float(p[0]), float(p[1]), 0.49), dark, false)
	_floor_glow(Vector3(abs_x, 0, cz), Vector2(2.6, 1.8), Color(0.1, 0.1, 0.05, 0.20))

# ---------------------------------------------------------------- zone 330: cowshed dairy
func _build_zone_330() -> void:
	var zx := 330.0
	_room(zx, Color("#c2ab88"), Color("#6d5539"), Color("#4a3826"), Color("#8f7450"), Color("#7a6040"))
	for px in [-4.2, 0.0, 4.2]:
		_box(Vector3(0.24, ROOM_H, 0.26), Vector3(zx + px, ROOM_H * 0.5, ROOM_ZB + 0.14), _mat(Color("#5a4230"), 0.95), false)
	_box(Vector3(ROOM_HX * 2.0, 0.22, 0.26), Vector3(zx, 5.1, ROOM_ZB + 0.14), _mat(Color("#5a4230"), 0.95), false)
	# hay bales stacked (left) + loft opening
	for hb in [[-4.35, 0.55], [-3.05, 0.55], [-3.05, 1.65], [-4.35, 1.65], [4.35, 0.55], [4.35, 1.65]]:
		_box(Vector3(1.24, 1.04, 1.15), Vector3(zx + float(hb[0]), float(hb[1]), -3.55), _mat(Color("#c9b06a"), 0.95), true)
		_box(Vector3(1.28, 0.09, 1.19), Vector3(zx + float(hb[0]), float(hb[1]) + 0.42, -3.55), _mat(Color("#a88a50"), 0.95), false)
	_box(Vector3(1.5, 1.5, 0.12), Vector3(zx - 3.7, 4.1, ROOM_ZB + 0.16), _mat(Color("#3a2c1e"), 0.95), false)
	# creamery sign on the back wall (between the posts)
	_panel(zx + 1.95, 4.02, 1.85, 0.80, Color("#4a3826"), Color("#c9a24a"))
	_label("MOLKEREI", Vector3(zx + 1.95, 4.10, ROOM_ZB + 0.22), Color(1.06, 0.94, 0.72), 34, 0.0060, 5, Color("#1a1208"))
	_label("TARANAKI · BUTTER & MILCH", Vector3(zx + 1.95, 3.78, ROOM_ZB + 0.22), Color(0.88, 0.82, 0.62), 15, 0.0034)
	# wall shelf (left) with butter boxes and cheese wheels
	_box(Vector3(2.0, 0.07, 0.36), Vector3(zx - 2.15, 3.30, ROOM_ZB + 0.36), _mat(Color("#6b4a2e"), 0.85), true)
	for bi in 4:
		_box(Vector3(0.36, 0.24, 0.28), Vector3(zx - 2.95 + float(bi) * 0.5, 3.47, ROOM_ZB + 0.38), _mat(Color("#e8d8a0") if bi % 2 == 0 else Color("#d8b870"), 0.85), false)
		_box(Vector3(0.20, 0.08, 0.02), Vector3(zx - 2.95 + float(bi) * 0.5, 3.47, ROOM_ZB + 0.53), _mat(Color("#a83a30"), 0.85), false)
	_cyl_p(self, 0.22, 0.22, 0.16, Vector3(zx - 1.55, 3.45, ROOM_ZB + 0.40), _mat(Color("#e8c050"), 0.7), Vector3.ZERO, false, 16)
	_cyl_p(self, 0.18, 0.18, 0.14, Vector3(zx - 1.55, 3.60, ROOM_ZB + 0.40), _mat(Color("#f0ca60"), 0.7), Vector3.ZERO, false, 16)
	# the long dairy counter with the churn row
	_counter(zx + 0.5, -2.75, 6.0, 1.3, 1.22, Color("#8a6a44"), Color("#cbb894"))
	for c in [[-2.1, 0.66], [-1.1, 0.86], [-0.1, 0.6], [1.0, 0.78], [2.1, 0.66]]:
		_churn(zx + float(c[0]), 1.24, -2.75, float(c[1]))
	# cheese wheels + cream crock + paddle on the counter
	_cyl_p(self, 0.26, 0.26, 0.18, Vector3(zx - 2.35, 1.32, -2.45), _mat(Color("#e8b84a"), 0.7), Vector3.ZERO, true, 18)
	_cyl_p(self, 0.22, 0.22, 0.16, Vector3(zx - 2.35, 1.49, -2.45), _mat(Color("#f0c25a"), 0.7), Vector3.ZERO, true, 18)
	_cyl_p(self, 0.20, 0.24, 0.26, Vector3(zx + 2.85, 1.37, -2.45), _mat(Color("#c9d8dc"), 0.45), Vector3.ZERO, true, 14)
	_box(Vector3(0.07, 0.05, 0.62), Vector3(zx + 2.45, 1.31, -2.4), _mat(Color("#9a7a4a"), 0.9), false, Vector3(0.0, 0.4, 0.0))
	# separator + milk cans on the floor
	_box(Vector3(1.2, 1.55, 0.95), Vector3(zx + 4.15, 1.72, -2.9), _mat(Color("#5f6f64"), 0.55, Color(0, 0, 0), 0.0, 0.35), true)
	_cyl_p(self, 0.38, 0.38, 0.52, Vector3(zx + 4.15, 2.62, -2.9), _mat(Color("#c9c2b2"), 0.4), Vector3.ZERO, true, 18)
	_halo_fx(Vector3(zx + 4.15, 2.76, -2.86), Vector2(1.2, 1.2), Color("#ffd8a0"), 0.22, "pulse", 1.5, 0.6)
	_sprite(zx - 4.35, 0.0, -1.55, 1.18, "milk_churn")
	_sprite(zx - 3.85, 0.0, -1.25, 1.00, "milk_churn", true)
	_sprite(zx + 4.15, 0.0, -0.55, 1.05, "milk_churn")
	_sprite(zx - 4.45, 0.0, -2.05, 1.65, "rake_shovel")
	_sprite(zx + 3.45, 3.62, ROOM_ZB + 0.24, 0.52, "wall_clock")
	# ---- cow in the stall (left, at 328.3)
	_cow_3d(zx - 2.4, -1.4, 0.42)
	for px in [-3.65, -1.15]:
		_box(Vector3(0.16, 1.6, 0.16), Vector3(zx + px, 0.80, -2.15), _mat(Color("#6b4a33"), 0.9), true)
	_box(Vector3(2.6, 0.11, 0.09), Vector3(zx - 2.4, 1.25, -2.15), _mat(Color("#7a5636"), 0.9), false)
	_box(Vector3(2.6, 0.09, 0.08), Vector3(zx - 2.4, 0.78, -2.15), _mat(Color("#7a5636"), 0.9), false)
	_box(Vector3(1.5, 0.32, 0.85), Vector3(zx - 3.6, 0.16, -2.85), _mat(Color("#c9b06a"), 0.95), true)
	_cyl_p(self, 0.26, 0.30, 0.34, Vector3(zx - 3.5, 0.17, -1.2), _mat(Color("#6b4a33"), 0.9), Vector3.ZERO, true, 14)
	# strings of onions / garlic + lantern hanging from the beam
	for hx in [2.9, 3.2, -0.6]:
		_cyl_p(self, 0.012, 0.012, 0.5, Vector3(zx + hx, 4.85, -2.6), _mat(Color("#5a4a30"), 0.9), Vector3.ZERO, false, 5)
		for k in 3:
			_sphere_p(self, 0.12, Vector3(zx + hx, 4.55 - float(k) * 0.22, -2.6), _mat(Color("#d8b06a") if hx > 0 else Color("#e8dcc0"), 0.9), Vector3(1.0, 0.85, 1.0), false)
	_cyl_p(self, 0.03, 0.03, 0.4, Vector3(zx + 1.1, 5.0, -2.0), _mat(Color("#3a3a3a"), 0.7), Vector3.ZERO, false, 5)
	_cyl_p(self, 0.14, 0.16, 0.28, Vector3(zx + 1.1, 4.72, -2.0), _mat(Color("#d8a040"), 0.4, Color("#ffcf70"), 0.9), Vector3.ZERO, false, 10)
	_halo_fx(Vector3(zx + 1.1, 4.66, -2.0), Vector2(1.6, 1.6), Color("#ffd88a"), 0.22, "pulse", 1.4, 0.4)
	# stool + pail foreground
	_box(Vector3(0.62, 0.10, 0.52), Vector3(zx + 2.1, 0.52, -1.5), _mat(Color("#8a6a44"), 0.95), true)
	for lx in [-0.22, 0.22]:
		_cyl_p(self, 0.04, 0.04, 0.52, Vector3(zx + 2.1 + lx, 0.26, -1.5), _mat(Color("#6b5236"), 0.9), Vector3.ZERO, false, 6)
	_cyl_p(self, 0.26, 0.22, 0.34, Vector3(zx + 3.1, 0.17, -1.15), _mat(Color("#b8c4cc"), 0.45, Color(0, 0, 0), 0.0, 0.35), Vector3.ZERO, true, 16)
	# window with daylight + a high dusty beam of light
	_window(zx, zx - 3.9, 4.05, 1.5, 1.8, Color("#6a5236"), Color("#cfe4ea"), Color("#7a6248"))
	_lamp_ceiling(zx, zx - 1.6, -1.9, Color("#ffd8a0"), 0.26)
	_lamp_ceiling(zx, zx + 2.5, -2.1, Color("#ffd8a0"), 0.26)
	_omni(Vector3(zx, 4.9, -2.2), Color("#ffdcae"), 1.4, 14.0, 1.2)
	_halo_fx(Vector3(zx - 1.2, 4.4, -3.4), Vector2(5.4, 2.2), Color("#ffe8c0"), 0.07, "pulse", 0.8, 0.2)
	_floor_glow(Vector3(zx, 0, -1.8), Vector2(11.0, 7.0), Color(1.0, 0.80, 0.50, 0.18))
	_motes(zx, 8, -3.0, 3.0, 1.8, 4.6, -2.5, 0.5, Color("#ffe8c4"), 0.32, 0.10)

func _churn(abs_x: float, base_y: float, cz: float, sc: float) -> void:
	_cyl_p(self, 0.32 * sc, 0.36 * sc, 0.82 * sc, Vector3(abs_x, base_y + 0.41 * sc, cz), _mat(Color("#b8c4cc"), 0.4, Color(0, 0, 0), 0.0, 0.4, 0.65), Vector3.ZERO, true, 18)
	_cyl_p(self, 0.34 * sc, 0.32 * sc, 0.13 * sc, Vector3(abs_x, base_y + 0.88 * sc, cz), _mat(Color("#8a9aa2"), 0.45, Color(0, 0, 0), 0.0, 0.3), Vector3.ZERO, true, 18)
	_cyl_p(self, 0.06 * sc, 0.06 * sc, 0.11 * sc, Vector3(abs_x, base_y + 1.0 * sc, cz), _mat(Color("#6b7a82"), 0.5), Vector3.ZERO, false, 8)
	_box(Vector3(0.36 * sc, 0.03, 0.03), Vector3(abs_x, base_y + 0.64 * sc, cz + 0.32 * sc), _mat(Color("#8a9aa2"), 0.5), false)

# ---------------------------------------------------------------- zone 360: government office
func _build_zone_360() -> void:
	var zx := 360.0
	var PZ := ROOM_ZB + 0.06
	_room(zx, Color("#d3d8c4"), Color("#7d8468"), Color("#4f5540"), Color("#b8bca8"), Color("#a2a690"))
	# wainscot panels
	_box(Vector3(ROOM_HX * 2.0, 1.5, 0.05), Vector3(zx, 0.78, PZ), _mat(Color("#7a6a50"), 0.9), false)
	for px in range(-5, 6, 1):
		_box(Vector3(0.05, 1.36, 0.03), Vector3(zx + float(px), 0.78, PZ + 0.03), _mat(Color("#5f523c"), 0.9), false)
	# the big department sign
	_panel(zx, 4.62, 4.5, 0.80, Color("#2f3a2e"), Color("#c9a24a"))
	_label("LANDWIRTSCHAFT", Vector3(zx, 4.72, PZ + 0.16), Color(1.04, 0.98, 0.80), 40, 0.0034, 5, Color("#12180e"))
	_label("ABTEILUNG UNKRAUTBEKÄMPFUNG · 1936", Vector3(zx, 4.36, PZ + 0.16), Color(0.84, 0.84, 0.64), 15, 0.0027)
	# chart 1: ragwort + chart 2: the "solution" can
	_panel(zx - 2.35, 3.05, 1.90, 2.0, Color("#efe8d2"), Color("#8a7654"))
	_label("RAGWORT", Vector3(zx - 2.35, 3.88, PZ + 0.16), Color(0.14, 0.12, 0.10), 24, 0.0032)
	_ragwort(zx - 3.55, 2.42, ROOM_ZB + 0.18, 0.8)
	_ragwort(zx - 3.1, 2.80, ROOM_ZB + 0.18, 0.95)
	_ragwort(zx - 2.65, 2.38, ROOM_ZB + 0.18, 0.72)
	_label("VORHER", Vector3(zx - 2.35, 2.22, PZ + 0.16), Color(0.34, 0.30, 0.22), 14, 0.0027)
	_panel(zx + 2.35, 3.05, 1.90, 2.0, Color("#dbe3d0"), Color("#4f6a3a"))
	_label("DIE LÖSUNG", Vector3(zx + 2.35, 3.88, PZ + 0.16), Color(0.12, 0.24, 0.10), 24, 0.0032)
	_box(Vector3(0.66, 1.05, 0.10), Vector3(zx + 2.95, 3.32, ROOM_ZB + 0.20), _mat(Color("#4f8a4a"), 0.6), false)
	_box(Vector3(0.52, 0.18, 0.12), Vector3(zx + 2.95, 3.92, ROOM_ZB + 0.20), _mat(Color("#3a6a38"), 0.6), false)
	_box(Vector3(0.40, 0.20, 0.03), Vector3(zx + 2.95, 3.35, ROOM_ZB + 0.27), _mat(Color("#f4eedc"), 0.9), false)
	_label("CHLORAT", Vector3(zx + 2.35, 3.05, ROOM_ZB + 0.26), Color(0.10, 0.22, 0.08), 20, 0.0034)
	_label("SPRITZEN · 100%", Vector3(zx + 2.35, 2.32, PZ + 0.16), Color(0.22, 0.30, 0.16), 14, 0.0027)
	# small portraits flanking the posters + wall clock above the sign
	_picture(zx - 4.25, 3.55, 0.72, 0.92, Color("#7a6a5a"), Color("#8a7654"))
	_picture(zx + 4.25, 3.55, 0.72, 0.92, Color("#6a7a8a"), Color("#8a7654"))
	_disc(zx, 5.62, ROOM_ZB + 0.10, 0.30, Color("#3a3a2a"), Color(0, 0, 0), 0.0, 28)
	_disc(zx, 5.62, ROOM_ZB + 0.15, 0.25, Color("#f2ead8"), Color(0, 0, 0), 0.0, 28)
	_box(Vector3(0.03, 0.15, 0.02), Vector3(zx, 5.68, ROOM_ZB + 0.19), _mat(Color("#1e1610"), 0.6), false)
	_box(Vector3(0.12, 0.03, 0.02), Vector3(zx + 0.05, 5.62, ROOM_ZB + 0.19), _mat(Color("#1e1610"), 0.6), false)
	_sprite(zx, 5.62, ROOM_ZB + 0.26, 0.74, "wall_clock")
	# the long counter the clerk stands behind
	_counter(zx, -2.55, 7.2, 1.5, 1.22, Color("#7a6a50"), Color("#cbb894"))
	_box(Vector3(2.4, 0.07, 1.1), Vector3(zx + 3.6, 1.26, -2.35), _mat(Color("#8a7a5a"), 0.8), false)
	for p in [[-2.6, 0.08], [-1.9, -0.04], [1.4, 0.05], [2.2, -0.03]]:
		_box(Vector3(0.56, 0.03, 0.72), Vector3(zx + float(p[0]), 1.28, -2.55 + float(p[1])), _mat(Color("#f4eedc"), 0.9), false)
	# desk kit: green lamp, ink + pen, stamp, ledgers, brass bell, tray
	_cyl_p(self, 0.11, 0.14, 0.06, Vector3(zx - 1.15, 1.25, -2.45), _mat(Color("#c9a24a"), 0.45), Vector3.ZERO, false, 14)
	_cyl_p(self, 0.03, 0.03, 0.30, Vector3(zx - 1.15, 1.42, -2.45), _mat(Color("#c9a24a"), 0.45), Vector3.ZERO, false, 8)
	_cyl_p(self, 0.23, 0.10, 0.17, Vector3(zx - 1.15, 1.62, -2.45), _mat(Color("#3f7a4a"), 0.5, Color("#3f7a4a"), 0.35), Vector3.ZERO, false, 14)
	_halo_fx(Vector3(zx - 1.15, 1.52, -2.42), Vector2(1.1, 1.0), Color("#ffe2a0"), 0.22, "pulse", 1.3, 0.5)
	_cyl_p(self, 0.07, 0.09, 0.12, Vector3(zx + 0.9, 1.31, -2.5), _mat(Color("#2a2a3a"), 0.5), Vector3.ZERO, false, 10)
	_cyl_p(self, 0.012, 0.012, 0.34, Vector3(zx + 0.95, 1.48, -2.48), _mat(Color("#e8e2d0"), 0.8), Vector3(0, 0, -0.4), false, 6)
	_cyl_p(self, 0.07, 0.07, 0.18, Vector3(zx + 0.2, 1.34, -2.75), _mat(Color("#6b4a30"), 0.8), Vector3.ZERO, false, 10)
	_cyl_p(self, 0.10, 0.10, 0.04, Vector3(zx + 0.2, 1.25, -2.75), _mat(Color("#c9a24a"), 0.45), Vector3.ZERO, false, 12)
	for lb in 3:
		_box(Vector3(0.46, 0.08, 0.34), Vector3(zx - 0.25 + float(lb) * 0.02, 1.27 + float(lb) * 0.08, -2.25), _mat(Color("#8a4a3a") if lb % 2 == 0 else Color("#3a5a4a"), 0.85), false, Vector3(0, 0.1 * float(lb), 0))
	_sphere_p(self, 0.09, Vector3(zx + 2.7, 1.33, -2.5), _mat(Color("#d8b04a"), 0.4, Color(0, 0, 0), 0.0, 0.6), Vector3(1.0, 0.85, 1.0), false)
	_box(Vector3(0.52, 0.05, 0.34), Vector3(zx + 2.7, 1.25, -2.5), _mat(Color("#2a2a2a"), 0.7), false)
	# visitor chairs in front of the counter + floor mat
	_chair(zx, zx - 2.2, -1.35, Color("#5f4a36"), 0.5)
	_chair(zx, zx + 2.2, -1.35, Color("#5f4a36"), -0.5)
	_box(Vector3(4.4, 0.03, 1.5), Vector3(zx, 0.015, -1.45), _mat(Color("#4a4a3a"), 0.95), false)
	_box(Vector3(4.0, 0.035, 1.2), Vector3(zx, 0.02, -1.45), _mat(Color("#6a6448"), 0.95), false)
	# filing cabinets behind at the edges + coat stand + fern
	_cabinet(zx - 4.85, -3.85, 1.5, 3.1, 0.85, Color("#7a6a50"))
	_cabinet(zx + 4.85, -3.85, 1.5, 3.1, 0.85, Color("#7a6a50"))
	for cy in [2.85, 2.25, 1.65]:
		_box(Vector3(1.3, 0.045, 0.05), Vector3(zx - 4.85, cy, -3.40), _mat(Color("#5a5040"), 0.8), false)
		_box(Vector3(1.3, 0.045, 0.05), Vector3(zx + 4.85, cy, -3.40), _mat(Color("#5a5040"), 0.8), false)
		_box(Vector3(0.30, 0.05, 0.04), Vector3(zx - 4.85, cy + 0.10, -3.37), _mat(Color("#c9a24a"), 0.45), false)
		_box(Vector3(0.30, 0.05, 0.04), Vector3(zx + 4.85, cy + 0.10, -3.37), _mat(Color("#c9a24a"), 0.45), false)
	_cyl_p(self, 0.06, 0.07, 1.95, Vector3(zx + 4.25, 0.98, -0.85), _mat(Color("#4a3a2a"), 0.85), Vector3.ZERO, true, 10)
	for ha in [0.0, 1.6, 3.2, 4.8]:
		_cyl_p(self, 0.025, 0.025, 0.30, Vector3(zx + 4.25 + cos(ha) * 0.14, 1.92, -0.85 + sin(ha) * 0.14), _mat(Color("#4a3a2a"), 0.85), Vector3(0.9 * sin(ha), 0, -0.9 * cos(ha)), false, 6)
	_cyl_p(self, 0.28, 0.26, 0.12, Vector3(zx + 4.25, 1.95, -0.85), _mat(Color("#2f2a24"), 0.85), Vector3.ZERO, false, 14)
	_sphere_p(self, 0.16, Vector3(zx + 4.25, 2.06, -0.85), _mat(Color("#2f2a24"), 0.85), Vector3(1.1, 0.6, 1.1), false)
	_box(Vector3(0.46, 0.95, 0.26), Vector3(zx + 4.25, 1.42, -0.80), _mat(Color("#4a3e30"), 0.9), true)
	_sprite(zx + 3.05, 0.0, -3.45, 1.50, "potted_plant")
	# fluorescent ceiling strip
	_box(Vector3(4.6, 0.10, 0.38), Vector3(zx, ROOM_H - 0.28, -1.9), _mat(Color("#f4fae8"), 0.4, Color("#eef8dc"), 1.4), false)
	_halo_fx(Vector3(zx, ROOM_H - 0.40, -1.9), Vector2(5.0, 1.5), Color("#f0fadc"), 0.16, "pulse", 1.0, 0.2)
	_omni(Vector3(zx, 5.2, -1.2), Color("#f0f6e4"), 1.6, 15.0, 1.15)
	_floor_glow(Vector3(zx, 0, -1.9), Vector2(11.0, 7.0), Color(1.0, 0.98, 0.82, 0.16))
	_motes(zx, 6, -3.0, 3.0, 2.2, 4.8, -2.5, 0.5, Color("#f2f8e8"), 0.26, 0.10)

# ---------------------------------------------------------------- zones 390 / 450: the sprayed field (morning / dusk)
func _build_field(zx: float, dusk: bool) -> void:
	var sky_hi := Color("#6fa6c4") if not dusk else Color("#383a66")
	var sky_mid := Color("#a6cfda") if not dusk else Color("#b85a4a")
	var sky_lo := Color("#d6e8d8") if not dusk else Color("#ffb060")
	_sky_wall(zx, 46.0, 100.0, 46.0, -26.0, sky_hi, sky_mid, sky_lo, 15.0, 4.0 if not dusk else 5.5)
	var hill_far := Color("#5f8a5a") if not dusk else Color("#343c4a")
	var hill_mid := Color("#6b9a64") if not dusk else Color("#2e4444")
	var hill_near := Color("#6f9664") if not dusk else Color("#283c34")
	_hill(zx - 18.0, -21.0, 16.0, 9.0, hill_far)
	_hill(zx - 3.0, -22.0, 18.0, 10.4, hill_mid)
	_hill(zx + 15.0, -21.0, 15.0, 8.4, hill_far)
	_hill(zx - 7.0, -16.0, 12.0, 6.6, hill_near)
	_hill(zx + 9.0, -16.5, 13.0, 7.0, hill_near)
	# sun + clouds
	if dusk:
		_sun(zx - 3.6, 3.9, -20.0, 1.85, Color("#ffe0a0"), Color("#ff9a4a"), 0.55)
		_cloud(zx - 13.0, 11.5, -22.0, 5.5, Color("#8a5a66"))
		_cloud(zx + 3.0, 13.0, -22.4, 6.5, Color("#7a4e60"))
		_cloud(zx + 13.0, 11.0, -22.2, 4.5, Color("#9a6260"))
	else:
		_sun(zx - 8.0, 5.8, -19.5, 1.35, Color("#fff4d8"), Color("#ffc890"), 0.5)
		_cloud(zx - 12.0, 12.5, -22.0, 5.0, Color("#f4efec"))
		_cloud(zx + 2.0, 14.4, -22.4, 6.2, Color("#f8f4f0"))
		_cloud(zx + 13.0, 12.4, -22.2, 4.6, Color("#eef0ee"))
	# painted trees along the hills (proplib sprites, tinted at dusk)
	var ftl := [["oak", -14.0, -12.2, 5.4], ["birch", -10.5, -11.8, 5.0], ["maple", -7.0, -12.2, 5.6], ["willow", 7.8, -12.0, 5.2], ["oak", 11.4, -11.6, 5.6], ["birch", 14.8, -12.2, 5.2]]
	var tmod := Color(1, 1, 1, 1) if not dusk else Color(0.62, 0.58, 0.66, 1)
	for i in range(ftl.size()):
		var ft: Array = ftl[i]
		_sprite(zx + float(ft[1]), 0.0, float(ft[2]), float(ft[3]), str(ft[0]), i % 2 == 1, null, tmod)
	# ground
	_box(Vector3(56.0, 0.06, 46.0), Vector3(zx, -0.03, 6.0), _mat(Color("#6f7f48") if not dusk else Color("#3c442c"), 0.95), false)
	# crop rows receding into the distance
	for row in range(12):
		var rz := -6.5 + float(row) * 1.75
		_box(Vector3(40.0, 0.05, 0.62), Vector3(zx, 0.02, rz), _mat(Color("#5f7040") if not dusk else Color("#2c3420"), 0.95), false)
	# real stalks near the camera (for the low shots) : a wheat patch around the middle
	for i in range(46):
		var sxp := zx - 3.2 + fmod(float(i) * 2.37, 6.4)
		var szp := 2.4 - fmod(float(i) * 1.13, 6.6)
		var sh := 0.42 + 0.22 * absf(sin(float(i) * 0.7))
		var scol := Color("#8a9a4a") if not dusk else Color("#6a7442")
		for b in 3:
			var ang := float(b) * 0.7 + float(i) * 0.4
			_box(Vector3(0.045, sh * (0.8 + 0.15 * float(b)), 0.045), Vector3(sxp + cos(ang) * 0.07, sh * 0.42, szp + sin(ang) * 0.07), _mat(scol if (i + b) % 2 == 0 else scol.lightened(0.12), 0.95), false, Vector3(0.1 * sin(ang), 0, 0.1 * cos(ang)))
		_box(Vector3(0.06, 0.18, 0.06), Vector3(sxp, sh * 0.86, szp), _mat(Color("#d8c060") if not dusk else Color("#b89a52"), 0.9), false)
	# a patch of ragwort in the crop (the flowers the spray will hit)
	for rs in [[-1.55, 0.9, 1.0], [-1.25, 1.4, 0.9], [-1.9, 1.6, 1.05], [-0.95, 1.05, 0.85], [-1.35, 1.9, 0.95], [-1.0, 1.7, 0.8]]:
		_ragwort(zx + float(rs[0]), 0.0, float(rs[1]), float(rs[2]))
	_sprite(zx - 2.30, 0.0, 1.35, 1.05, "gorse_bush", false, null, tmod)
	_sprite(zx - 1.20, 0.0, 2.00, 1.00, "gorse_bush", true, null, tmod)
	_sprite(zx - 2.85, 0.0, 0.60, 0.92, "gorse_bush", true, null, tmod)
	_sprite(zx - 1.85, 0.0, 2.25, 0.40, "weeds_dandelions", false, null, tmod)
	# ---- the sprayer cart: timber chassis, copper tank, boom, wheels
	var rig_x := zx + 1.85
	var wood := _mat(Color("#6b4a30") if not dusk else Color("#4a3424"), 0.9)
	var metal := _mat(Color("#8a8f7a") if not dusk else Color("#6a6e62"), 0.55, Color(0, 0, 0), 0.0, 0.35)
	var tankm := _mat(Color("#9a7a3c") if not dusk else Color("#7a6234"), 0.5, Color(0, 0, 0), 0.0, 0.4)
	_box(Vector3(3.3, 0.22, 1.9), Vector3(rig_x, 1.12, -1.4), wood, true)
	_cyl_p(self, 0.86, 0.86, 1.75, Vector3(rig_x, 2.10, -1.4), tankm, Vector3.ZERO, true, 22)
	_cylinder_lid(rig_x, 2.98, -1.4, 0.92, 0.10, metal)
	for hy in [1.55, 2.65]:
		_cyl_p(self, 0.885, 0.885, 0.09, Vector3(rig_x, hy, -1.4), metal, Vector3.ZERO, false, 22)
	_box(Vector3(0.5, 0.10, 0.5), Vector3(rig_x, 3.06, -1.4), metal, false)
	for wl in [-1.55, 1.55]:
		_cyl_p(self, 0.72, 0.72, 0.34, Vector3(rig_x + wl, 0.72, -1.4), _mat(Color("#2a2a2c"), 0.9), Vector3(0, 0, PI * 0.5), true, 20)
		_cyl_p(self, 0.26, 0.26, 0.38, Vector3(rig_x + wl, 0.72, -1.4), wood, Vector3(0, 0, PI * 0.5), false, 14)
	# small lantern on the cart for the dusk version
	if dusk:
		_cyl_p(self, 0.10, 0.12, 0.24, Vector3(rig_x + 1.35, 1.42, -0.55), _mat(Color("#d8a040"), 0.4, Color("#ffd070"), 1.0), Vector3.ZERO, false, 10)
		_halo_fx(Vector3(rig_x + 1.35, 1.38, -0.55), Vector2(1.8, 1.8), Color("#ffd27a"), 0.30, "pulse", 1.3, 0.4)
	# boom across the back with drop pipes + nozzles
	_box(Vector3(9.4, 0.11, 0.11), Vector3(rig_x, 1.24, -0.2), metal, false)
	for bx in range(-4, 5):
		_cyl_p(self, 0.05, 0.05, 0.46, Vector3(rig_x - 4.4 + (float(bx) + 4.0) * 1.1, 1.0, -0.2), _mat(Color("#c9c2b2"), 0.6), Vector3.ZERO, false, 6)
		_halo_fx(Vector3(rig_x - 4.4 + (float(bx) + 4.0) * 1.1, 0.78, -0.15), Vector2(1.3, 1.7), Color("#e0f0f6") if not dusk else Color("#ffe2c0"), 0.13, "pulse", 1.25, float(bx))
	# visible mist puffs falling from the boom (white-blue puffs, stronger than the old faint sheets)
	_puffs([[rig_x - 4.2, 0.80, -0.1, 1.5, 1.6], [rig_x - 3.2, 0.78, -0.1, 1.7, 1.8], [rig_x - 2.2, 0.78, -0.1, 1.8, 1.9], [rig_x - 1.2, 0.80, -0.1, 1.9, 2.0], [rig_x - 0.2, 0.80, -0.1, 1.9, 2.0], [rig_x + 0.8, 0.80, -0.1, 1.8, 1.9], [rig_x + 1.8, 0.80, -0.1, 1.7, 1.8], [rig_x + 2.8, 0.80, -0.1, 1.5, 1.6]], Color("#f2fbff") if not dusk else Color("#ffe8c8"), 0.62, 0.0, 999.0)
	_puffs([[rig_x - 3.6, 0.45, 0.1, 1.5, 1.3], [rig_x - 1.8, 0.45, 0.1, 1.6, 1.4], [rig_x + 0.0, 0.45, 0.1, 1.6, 1.4], [rig_x + 1.8, 0.45, 0.1, 1.5, 1.3]], Color("#ffffff") if not dusk else Color("#fff0d8"), 0.50, 0.0, 999.0)
	for i in range(9):
		_halo_fx(Vector3(rig_x - 6.0 + float(i) * 1.7, 0.95 + float(i % 3) * 0.28, 0.5 + float(i % 2) * 0.7), Vector2(4.2, 2.2), Color("#d8ecf4") if not dusk else Color("#ffe8cc"), 0.085, "pulse", 0.72 + float(i) * 0.05, float(i))
	# the sprayed trousers on a wooden rack (visible for shot 34 only: 36.45 - 37.65 s)
	var rack := Node3D.new()
	add_child(rack)
	_box_p(rack, Vector3(0.10, 2.7, 0.10), Vector3(zx - 1.25, 1.35, -0.95), _mat(Color("#6b4a33"), 0.9), true)
	_box_p(rack, Vector3(0.10, 2.7, 0.10), Vector3(zx + 0.05, 1.35, -0.95), _mat(Color("#6b4a33"), 0.9), true)
	_box_p(rack, Vector3(1.38, 0.08, 0.08), Vector3(zx - 0.60, 2.66, -0.95), _mat(Color("#6b4a33"), 0.9), false)
	var tr_rack := _trousers_3d(zx - 0.65, 2.60, -0.88, 0.95)
	rack.add_child(tr_rack)
	_fx_node(rack, 36.45, 37.65)
	_puffs([[zx - 0.65, 2.05, -0.80, 1.5, 1.6], [zx - 0.65, 2.65, -0.80, 1.35, 1.45], [zx - 0.65, 3.20, -0.80, 1.1, 1.2]], Color("#ffffff") if not dusk else Color("#ffe8cc"), 0.55, 36.45, 37.65)
	# small farmhouse + fence at the edges
	_box(Vector3(3.4, 2.7, 3.0), Vector3(zx - 10.0, 1.35, -9.6), _mat(Color("#c9b490") if not dusk else Color("#5a4a4a"), 0.95), true)
	_box(Vector3(3.9, 0.28, 3.4), Vector3(zx - 10.0, 2.85, -9.6), _mat(Color("#5a4030") if not dusk else Color("#302a32"), 0.95), true)
	_fence(zx, -9.0, -4.6, -4.2, 0.95, Color("#7a6a4a") if not dusk else Color("#3a3440"), 2.0)
	_fence(zx, 5.0, 9.0, -4.2, 0.95, Color("#7a6a4a") if not dusk else Color("#3a3440"), 2.0)
	_motes(zx, 12, -3.0, 3.0, 0.9, 4.2, -1.5, 2.2, Color("#fff8e0") if not dusk else Color("#ffd8b0"), 0.32 if not dusk else 0.36, 0.12)
	# light: morning warm low sun vs dusk orange glow + cool sky fill
	if dusk:
		_omni(Vector3(zx - 6.0, 3.2, -14.0), Color("#ff9a50"), 1.7, 34.0, 0.95)
		_omni(Vector3(zx + 2.0, 6.5, 4.0), Color("#5a68a8"), 0.55, 24.0, 1.3)
		_floor_glow(Vector3(zx, 0, 1.0), Vector2(30.0, 18.0), Color(1.0, 0.56, 0.30, 0.20))
	else:
		_omni(Vector3(zx - 7.0, 6.0, -13.0), Color("#ffb070"), 2.2, 36.0, 0.9)
		_omni(Vector3(zx + 3.0, 6.0, 3.0), Color("#cfe4f0"), 0.9, 22.0, 1.2)
		_floor_glow(Vector3(zx, 0, 1.0), Vector2(28.0, 16.0), Color(1.0, 0.72, 0.46, 0.14))

func _build_zone_390() -> void:
	_build_field(390.0, false)

func _build_zone_450() -> void:
	_build_field(450.0, true)

# ---------------------------------------------------------------- zone 420: village store
func _build_zone_420() -> void:
	var zx := 420.0
	var PZ := ROOM_ZB + 0.06
	_room(zx, Color("#d8c9a2"), Color("#8a6a44"), Color("#4a3826"), Color("#b09a72"), Color("#9a865e"))
	# timber storefront sign
	_panel(zx, 4.72, 5.2, 0.92, Color("#4a3a2a"), Color("#c9a24a"))
	_label("SATTEL & SÄCKEL", Vector3(zx, 4.86, PZ + 0.16), Color(1.08, 0.96, 0.74), 46, 0.0072, 6, Color("#1a1208"))
	_label("LANDHANDEL · SEIT 1912", Vector3(zx, 4.44, PZ + 0.16), Color(0.90, 0.82, 0.62), 20, 0.0042)
	# shelves: left wall full width, right narrower (the window takes the middle-right)
	_shelf_row(zx, zx - 3.55, 4.30, 3.4, Color("#7a5a3c"), [Color("#c9a24a"), Color("#8a5a34"), Color("#5f7a4a"), Color("#b8403a"), Color("#7a8a9a")])
	_shelf_row(zx, zx - 3.55, 3.20, 3.4, Color("#7a5a3c"), [Color("#8a5a34"), Color("#c9a24a"), Color(0, 0, 0), Color("#b8403a"), Color("#5f7a4a")])
	_shelf_row(zx, zx - 3.55, 2.10, 3.4, Color("#7a5a3c"), [Color("#5f7a4a"), Color("#b8403a"), Color("#7a8a9a"), Color("#c9a24a"), Color("#8a5a34")])
	for sy in [4.30, 3.20, 2.10]:
		_shelf_row(zx, zx + 4.35, sy, 1.45, Color("#7a5a3c"), [Color("#8a5a34"), Color("#c9a24a"), Color("#b8403a"), Color("#5f7a4a")])
	# the famous empty slot (no weedkiller any more) on the middle left shelf: a card in the gap
	_box(Vector3(0.60, 0.34, 0.05), Vector3(zx - 3.55, 3.42, ROOM_ZB + 0.50), _mat(Color("#f4eedc"), 0.9), false)
	_label("AUSVERKAUFT", Vector3(zx - 3.55, 3.43, ROOM_ZB + 0.56), Color(0.14, 0.12, 0.10), 18, 0.0052, 0, Color("#1a1208"))
	_label("KEIN UNKRAUTMITTEL", Vector3(zx - 3.55, 3.33, ROOM_ZB + 0.56), Color(0.40, 0.22, 0.16), 12, 0.0040)
	# a few glass jars + bottles in front of the shelf edges
	for jx in [-4.55, -3.95, -2.65, -2.05]:
		_cyl_p(self, 0.11, 0.12, 0.30, Vector3(zx + jx, 4.52, ROOM_ZB + 0.42), _mat(Color("#c9d8a8"), 0.4, Color("#c9d8a8"), 0.15), Vector3.ZERO, false, 12)
		_cyl_p(self, 0.07, 0.07, 0.06, Vector3(zx + jx, 4.70, ROOM_ZB + 0.42), _mat(Color("#8a5a34"), 0.7), Vector3.ZERO, false, 10)
	# the window (right of centre, at 422.35) with the ragwort still flowering outside
	_window(zx, zx + 2.35, 3.78, 1.55, 1.85, Color("#6a5236"), Color("#dbeeb4"), Color("#8a6a44"))
	_ragwort(zx + 2.08, 2.86, ROOM_ZB + 0.18, 0.46)
	_ragwort(zx + 2.62, 2.87, ROOM_ZB + 0.18, 0.40)
	_ragwort(zx + 2.36, 2.85, ROOM_ZB + 0.18, 0.34)
	_halo_fx(Vector3(zx + 2.35, 3.75, ROOM_ZB + 0.22), Vector2(2.4, 2.4), Color("#f2f2b0"), 0.16, "pulse", 0.8, 0.4)
	# grain sacks stacked on the floor (left corner + under the window)
	_sprite(zx - 3.25, 0.0, -3.30, 1.32, "feed_sacks")
	_sprite(zx + 2.85, 0.0, -3.30, 1.14, "feed_sacks", true)
	# the long shop counter
	_counter(zx - 0.7, -2.45, 5.6, 1.35, 1.2, Color("#7a5a3c"), Color("#cbb894"))
	# goods on the counter: big jar, board, scale, cheese, jars, lantern, string roll
	_cyl_p(self, 0.22, 0.26, 0.52, Vector3(zx - 2.1, 1.46, -2.35), _mat(Color("#c9a24a"), 0.45, Color(0, 0, 0), 0.0, 0.45), Vector3.ZERO, true, 16)
	_cyl_p(self, 0.16, 0.18, 0.10, Vector3(zx - 2.1, 1.75, -2.35), _mat(Color("#8a5a34"), 0.7), Vector3.ZERO, false, 12)
	_box(Vector3(0.9, 0.06, 0.7), Vector3(zx + 0.2, 1.24, -2.40), _mat(Color("#8a6a44"), 0.8), false)
	_box(Vector3(0.52, 0.10, 0.42), Vector3(zx + 0.2, 1.32, -2.40), _mat(Color("#5f6f64"), 0.6, Color(0, 0, 0), 0.0, 0.35), false)
	_disc(zx + 0.2, 1.42, -2.40, 0.20, Color("#d9d2c0"), Color(0, 0, 0), 0.0, 20)
	_cyl_p(self, 0.03, 0.03, 0.34, Vector3(zx + 0.72, 1.44, -2.40), _mat(Color("#8a8a92"), 0.5), Vector3.ZERO, false, 8)
	_box(Vector3(0.36, 0.30, 0.36), Vector3(zx + 0.72, 1.26, -2.40), _mat(Color("#c9a24a"), 0.5), true)
	for jx2 in [-1.15, -0.75, -0.35, 0.05]:
		_cyl_p(self, 0.10, 0.11, 0.28, Vector3(zx + jx2, 1.40, -2.55), _mat(Color("#d8c890") if jx2 > -1.0 else Color("#b8403a"), 0.45, Color(0, 0, 0), 0.0, 0.2), Vector3.ZERO, false, 12)
	_cyl_p(self, 0.12, 0.14, 0.30, Vector3(zx + 1.75, 1.37, -2.5), _mat(Color("#d8a040"), 0.4, Color("#ffcf70"), 0.8), Vector3.ZERO, false, 12)
	_halo_fx(Vector3(zx + 1.75, 1.53, -2.5), Vector2(1.4, 1.4), Color("#ffd88a"), 0.2, "pulse", 1.4, 0.6)
	_cyl_p(self, 0.14, 0.14, 0.10, Vector3(zx + 1.35, 1.29, -2.2), _mat(Color("#e8dcc0"), 0.8), Vector3.ZERO, false, 14)
	# barrels + crate + broom near the left shelf
	_sprite(zx - 4.35, 0.0, -2.25, 1.55, "barrels_stacked")
	_box(Vector3(0.9, 0.6, 0.7), Vector3(zx - 2.35, 0.30, -1.55), _mat(Color("#9a7a4a"), 0.9), true)
	_box(Vector3(0.72, 0.24, 0.02), Vector3(zx - 2.35, 0.42, -1.19), _mat(Color("#e8dec0"), 0.9), false)
	_cyl_p(self, 0.025, 0.03, 1.35, Vector3(zx + 4.72, 0.68, -1.7), _mat(Color("#8a6a44"), 0.9), Vector3(0, 0, 0.16), false, 8)
	_box(Vector3(0.44, 0.20, 0.10), Vector3(zx + 4.85, 0.06, -1.7), _mat(Color("#c9a24a"), 0.9), false)
	# hanging scales + strings of goods from the ceiling beam
	_box(Vector3(0.95, 0.05, 0.07), Vector3(zx - 3.55, 4.95, -2.2), _mat(Color("#5a4a30"), 0.85), false)
	_segment(Vector3(zx - 3.95, 4.93, -2.2), Vector3(zx - 3.95, 4.55, -2.2), 0.012, _mat(Color("#8a8a92"), 0.6), false)
	_cyl_p(self, 0.19, 0.0, 0.10, Vector3(zx - 3.95, 4.50, -2.2), _mat(Color("#b8b2a2"), 0.5, Color(0, 0, 0), 0.0, 0.5), Vector3.ZERO, false, 14)
	_segment(Vector3(zx - 3.15, 4.93, -2.2), Vector3(zx - 3.15, 4.58, -2.2), 0.012, _mat(Color("#8a8a92"), 0.6), false)
	_disc(zx - 3.15, 4.54, -2.2, 0.17, Color("#b8b2a2"), Color(0, 0, 0), 0.0, 16)
	for hx in [1.6, 1.95, 3.4]:
		_cyl_p(self, 0.012, 0.012, 0.45, Vector3(zx + hx, 4.90, -2.5), _mat(Color("#5a4a30"), 0.9), Vector3.ZERO, false, 5)
		for k in 3:
			_sphere_p(self, 0.11, Vector3(zx + hx, 4.60 - float(k) * 0.20, -2.5), _mat(Color("#c98a3a") if hx < 3.0 else Color("#e8dcc0"), 0.9), Vector3(1.0, 0.85, 1.0), false)
	# entrance mat + potted plant by the counter end
	_box(Vector3(2.2, 0.03, 1.1), Vector3(zx + 2.2, 0.015, -1.2), _mat(Color("#6a4a30"), 0.95), false)
	_sprite(zx - 4.45, 0.0, -0.95, 1.48, "potted_plant")
	# warm light
	_lamp_ceiling(zx, zx - 2.6, -1.7, Color("#ffd8a0"), 0.28)
	_lamp_ceiling(zx, zx + 2.4, -1.9, Color("#ffd8a0"), 0.28)
	_omni(Vector3(zx - 0.4, 5.0, -1.5), Color("#ffdcae"), 1.5, 15.0, 1.15)
	_floor_glow(Vector3(zx, 0, -1.6), Vector2(13.0, 8.0), Color(1.0, 0.80, 0.52, 0.18))
	_floor_glow(Vector3(zx + 2.35, 0, -3.0), Vector2(3.4, 3.6), Color(0.80, 0.94, 0.50, 0.16))
	_motes(zx, 7, -3.0, 3.0, 1.8, 4.6, -2.5, 0.6, Color("#ffe4b8"), 0.30, 0.10)
