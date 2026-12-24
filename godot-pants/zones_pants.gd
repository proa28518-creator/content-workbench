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
