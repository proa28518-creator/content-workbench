# ================================================================ PANTS HD-2D sets (v2) x = 240 .. 420
# The Exploding Trousers (NZ 1931): parlour, wash-line yard, ragwort pasture, cowshed dairy,
# government office, sprayed field, village store.
# Sets are boxed "dollhouse" stages: back wall z=-4.6, side walls at x=+-5.2 out to z=+2.0,
# ceiling at 6.4. Cameras sit at z ~= 5.4-6.4 so the wall, floor and ceiling frame the shot.
# Everything is a pure function of t (safe to shard).

const ROOM_HX := 5.2
const ROOM_ZB := -4.6
const ROOM_ZF := 2.0
const ROOM_H := 6.4

# ---------------------------------------------------------------- shared set helpers
func _room(zx: float, wall: Color, low: Color, trim: Color, floor_a: Color, floor_b: Color, extra_w: float = 0.0) -> void:
	var hx := ROOM_HX + extra_w
	_wall_shell(zx, wall, low, trim, ROOM_H, hx)
	_tile_floor(zx, floor_a, floor_a.darkened(0.35), floor_b, 9, 9, 0.5, 0.45)
	# side walls + ceiling: the cutaway stage that makes the room read
	for sx in [-1.0, 1.0]:
		_box(Vector3(0.22, ROOM_H, ROOM_ZF - ROOM_ZB), Vector3(zx + sx * hx, ROOM_H * 0.5, (ROOM_ZF + ROOM_ZB) * 0.5), _mat(wall.darkened(0.18), 0.94), true)
		_box(Vector3(0.30, 1.10, ROOM_ZF - ROOM_ZB), Vector3(zx + sx * (hx - 0.02), 0.55, (ROOM_ZF + ROOM_ZB) * 0.5), _mat(low, 0.9), false)
		_box(Vector3(0.24, 0.10, ROOM_ZF - ROOM_ZB), Vector3(zx + sx * (hx - 0.02), 1.14, (ROOM_ZF + ROOM_ZB) * 0.5), _mat(trim, 0.85), false)
	_box(Vector3(hx * 2.0, 0.20, ROOM_ZF - ROOM_ZB), Vector3(zx, ROOM_H, (ROOM_ZF + ROOM_ZB) * 0.5), _mat(trim.darkened(0.35), 0.95), false)
	# ceiling beams
	for bz in [ROOM_ZB + 1.1, ROOM_ZB + 3.4, ROOM_ZB + 5.6]:
		_box(Vector3(hx * 2.0, 0.16, 0.22), Vector3(zx, ROOM_H - 0.12, bz), _mat(trim.darkened(0.5), 0.95), false)
	# wainscot rail on the back wall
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
		_box(Vector3(step * 0.62, 0.34, 0.28), Vector3(gx, cy + 0.21, ROOM_ZB + 0.36), _mat(gc, 0.75), false)
		_box(Vector3(step * 0.64, 0.08, 0.30), Vector3(gx, cy + 0.39, ROOM_ZB + 0.36), _mat(gc.darkened(0.3), 0.8), false)
		_box(Vector3(step * 0.34, 0.10, 0.02), Vector3(gx, cy + 0.20, ROOM_ZB + 0.51), _mat(Color("#f2ecdc"), 0.9), false)
	# brackets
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

# ---------------------------------------------------------------- zone 240: the parlour
func _build_zone_240() -> void:
	var zx := 240.0
	var PZ := ROOM_ZB + 0.06
	_room(zx, Color("#e3cfa8"), Color("#6b4a30"), Color("#4a3222"), Color("#a9855a"), Color("#8f6e46"))
	# wallpaper stripes + picture rail
	for px in [-4.2, -2.6, 2.6, 4.2]:
		_box(Vector3(0.05, ROOM_H - 1.4, 0.02), Vector3(zx + px, 3.9, PZ), _mat(Color("#cdb689"), 0.92), false)
	_box(Vector3(ROOM_HX * 2.0, 0.07, 0.06), Vector3(zx, 4.62, PZ), _mat(Color("#7a5636"), 0.85), false)
	# ---- the stove wall (left): cast-iron range, chimney, fire glow, kettle
	_box(Vector3(1.9, 2.2, 1.1), Vector3(zx - 3.5, 1.10, -3.85), _mat(Color("#33343c"), 0.62, Color(0, 0, 0), 0.0, 0.35), true)
	_box(Vector3(2.02, 0.14, 1.22), Vector3(zx - 3.5, 2.24, -3.85), _mat(Color("#1e1f26"), 0.6), false)
	_box(Vector3(0.74, 0.46, 0.06), Vector3(zx - 3.5, 0.70, -3.28), _mat(Color("#ff7a2e"), 0.3, Color("#ff7a2e"), 2.4), false)
	_halo_fx(Vector3(zx - 3.5, 0.70, -3.20), Vector2(1.9, 1.4), Color("#ff9a44"), 0.40, "pulse", 2.2, 0.4)
	_cyl_p(self, 0.20, 0.24, 1.6, Vector3(zx - 3.5, 3.5, -3.85), _mat(Color("#2a2a32"), 0.8), Vector3.ZERO, false, 12)
	_cyl_p(self, 0.22, 0.20, 0.18, Vector3(zx - 3.5, 4.36, -3.85), _mat(Color("#1e1f26"), 0.7), Vector3.ZERO, false, 12)
	_cyl_p(self, 0.13, 0.15, 0.22, Vector3(zx - 4.05, 2.40, -3.55), _mat(Color("#b8b2a2"), 0.35, Color(0, 0, 0), 0.0, 0.5), Vector3.ZERO, false, 14)
	# firewood crate
	_box(Vector3(1.2, 0.6, 0.7), Vector3(zx - 2.05, 0.30, -3.3), _mat(Color("#7a5a3a"), 0.9), true)
	for lx in [-0.34, 0.0, 0.34]:
		_cyl_p(self, 0.08, 0.08, 0.9, Vector3(zx - 2.05 + lx, 0.66, -3.3), _mat(Color("#5f4228"), 0.92), Vector3(0, 0, PI * 0.5), false, 8)
	# ---- the dresser (right) with plates and jugs
	_box(Vector3(2.0, 2.1, 0.7), Vector3(zx + 3.15, 1.05, -3.95), _mat(Color("#8a5f3c"), 0.85), true)
	_box(Vector3(2.1, 0.12, 0.8), Vector3(zx + 3.15, 2.16, -3.95), _mat(Color("#5f4028"), 0.85), false)
	for sy in [2.42, 2.92]:
		_box(Vector3(1.7, 0.06, 0.34), Vector3(zx + 3.15, sy, -4.05), _mat(Color("#6b4a2e"), 0.85), true)
		for i in range(5):
			_disc(zx + 2.52 + float(i) * 0.31, sy + 0.22, ROOM_ZB + 0.24, 0.13, Color("#e8e2d0"), Color("#e8e2d0"), 0.12, 16)
	_cyl_p(self, 0.16, 0.18, 0.34, Vector3(zx + 2.55, 3.28, -4.10), _mat(Color("#c9d8dc"), 0.4), Vector3.ZERO, false, 14)
	# ---- the trousers on the peg (centre-right): the hero object of the opening
	_box(Vector3(0.10, 0.10, 0.06), Vector3(zx + 1.45, 4.32, PZ - 0.02), _mat(Color("#2a1e14"), 0.7), false)
	_box(Vector3(0.62, 0.05, 0.03), Vector3(zx + 1.45, 4.28, ROOM_ZB + 0.12), _mat(Color("#2a1e14"), 0.7), false)
	var tr := _trousers_3d(zx + 1.45, 4.24, ROOM_ZB + 0.22, 1.35)
	fx_vis.append({"items": [{"n": tr}], "t0": 0.0, "t1": 999.0, "speed": 1.0, "phase": 0.0})
	var smoke := _halo_fx(Vector3(zx + 1.45, 4.5, ROOM_ZB + 0.34), Vector2(1.5, 2.4), Color("#eef0f4"), 0.0, "pulse", 1.0, 0.0)
	fx_vis.append({"items": [{"m": smoke, "b": 0.20}], "t0": 8.6, "t1": 13.4, "speed": 1.6, "phase": 0.3})
	# ---- armchair + side table + rug (foreground, gives depth)
	_box(Vector3(1.7, 0.5, 1.3), Vector3(zx + 3.3, 0.42, -1.35), _mat(Color("#8a3a30"), 0.92), true)
	_box(Vector3(1.7, 0.8, 0.4), Vector3(zx + 3.3, 0.85, -1.95), _mat(Color("#9a4438"), 0.92), true)
	for sx in [-0.78, 0.78]:
		_box(Vector3(0.22, 0.62, 1.3), Vector3(zx + 3.3 + sx, 0.78, -1.35), _mat(Color("#7c3229"), 0.92), true)
	_table(zx, zx * 0.0 + (zx + 0.6), -1.9, 0.9, 0.7, Color("#6b4a30"))
	_cyl_p(self, 0.14, 0.16, 0.30, Vector3(zx + 0.6, 1.22, -1.9), _mat(Color("#c9a24a"), 0.4, Color(0, 0, 0), 0.0, 0.4), Vector3.ZERO, false, 14)
	_halo_fx(Vector3(zx + 0.6, 1.46, -1.9), Vector2(1.1, 1.1), Color("#ffcf80"), 0.26, "pulse", 1.6, 0.8)
	_box(Vector3(4.8, 0.03, 3.4), Vector3(zx + 0.9, 0.015, -1.5), _mat(Color("#7c2a28"), 0.95), false)
	_box(Vector3(4.2, 0.035, 2.8), Vector3(zx + 0.9, 0.02, -1.5), _mat(Color("#b08a3a"), 0.95), false)
	_box(Vector3(3.5, 0.045, 2.2), Vector3(zx + 0.9, 0.025, -1.5), _mat(Color("#6e2624"), 0.95), false)
	# ---- framed family photo + clock (upper wall, fills the top of frame)
	_panel(zx - 1.3, 4.88, 1.5, 1.1, Color("#3a2a1c"), Color("#c9a24a"), ROOM_ZB + 0.02, 0.045)
	_label("FAMILIE", Vector3(zx - 1.3, 4.96, PZ + 0.16), Color(0.92, 0.86, 0.70), 26, 0.0034, 3, Color("#1a1208"))
	_disc(zx + 4.15, 5.02, ROOM_ZB + 0.10, 0.62, Color("#c9a24a"), Color(0, 0, 0), 0.0, 36)
	_disc(zx + 4.15, 5.02, ROOM_ZB + 0.15, 0.54, Color("#f2ead8"), Color(0, 0, 0), 0.0, 36)
	_box(Vector3(0.05, 0.32, 0.02), Vector3(zx + 4.15, 5.14, ROOM_ZB + 0.19), _mat(Color("#1e1610"), 0.6), false)
	_box(Vector3(0.26, 0.05, 0.02), Vector3(zx + 4.26, 5.02, ROOM_ZB + 0.19), _mat(Color("#1e1610"), 0.6), false)
	# ---- windows (warm rain outside) + lamps
	_window(zx, zx - 4.55, 3.85, 1.55, 1.95, Color("#6b4a30"), Color("#cfe2e8"), Color("#8a3a30"))
	# light: one warm ceiling lamp + the fire, low ambient from the room itself
	_lamp_ceiling(zx, zx + 0.9, -1.4, Color("#ffd8a0"), 0.30)
	_omni(Vector3(zx + 0.9, 5.1, -1.3), Color("#ffd0a0"), 1.5, 13.0, 1.1)
	_omni(Vector3(zx - 3.5, 1.2, -3.2), Color("#ff8a3a"), 1.0, 6.0, 1.6)
	_floor_glow(Vector3(zx - 3.2, 0, -2.4), Vector2(4.0, 3.6), Color(1.0, 0.50, 0.18, 0.28))
	_floor_glow(Vector3(zx + 0.9, 0, -1.4), Vector2(7.0, 5.6), Color(1.0, 0.74, 0.44, 0.18))
	_floor_glow(Vector3(zx + 1.45, 0, -3.4), Vector2(2.6, 2.2), Color(0.95, 0.42, 0.26, 0.16))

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
	# waistband + seat
	_box_p(piv, Vector3(0.64 * sc, 0.14 * sc, 0.16 * sc), Vector3(0, -0.07 * sc, 0), dark, false)
	_box_p(piv, Vector3(0.58 * sc, 0.26 * sc, 0.15 * sc), Vector3(0, -0.26 * sc, 0), cloth, false)
	# two legs, slightly apart
	for lx in [-0.17, 0.17]:
		_box_p(piv, Vector3(0.25 * sc, 0.72 * sc, 0.14 * sc), Vector3(lx * sc, -0.74 * sc, 0), cloth, false)
		_box_p(piv, Vector3(0.27 * sc, 0.05 * sc, 0.15 * sc), Vector3(lx * sc, -1.11 * sc, 0), dark, false)
	# braces
	for lx in [-0.22, 0.22]:
		_box_p(piv, Vector3(0.05 * sc, 0.34 * sc, 0.03), Vector3(lx * sc, -0.02 * sc, 0.09 * sc), brace, false)
	# waist buttons
	for lx in [-0.24, 0.24]:
		_sphere_p(piv, 0.022 * sc, Vector3(lx * sc, -0.26 * sc, 0.09 * sc), _mat(Color("#c9a24a"), 0.4), Vector3.ONE, false)
	return piv

# ---------------------------------------------------------------- zone 270: the wash line yard
func _build_zone_270() -> void:
	var zx := 270.0
	# sky wall + a proper rolling-hill horizon (domes, layered back to front)
	_box(Vector3(60.0, 22.0, 0.4), Vector3(zx, 11.0, -24.0), _mat(Color("#a8ccd8"), 0.95), false)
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
	# grass ground + dirt yard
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
	# farmhouse left + shed right (both read at the frame edges)
	_box(Vector3(7.0, 5.6, 6.0), Vector3(zx - 8.6, 2.8, -8.2), _mat(Color("#d3bc96"), 0.95), true)
	_box(Vector3(7.8, 0.34, 6.8), Vector3(zx - 8.6, 5.7, -8.2), _mat(Color("#6b4a33"), 0.92), true)
	for wx in [-10.4, -8.6, -6.8]:
		_box(Vector3(0.95, 1.15, 0.05), Vector3(zx + wx, 3.6, -5.18), _mat(Color("#cfe4ea"), 0.2, Color("#cfe4ea"), 0.7), false)
	_box(Vector3(0.95, 2.0, 0.06), Vector3(zx - 8.6, 1.0, -5.17), _mat(Color("#7a5030"), 0.9), false)
	_box(Vector3(3.6, 3.6, 3.0), Vector3(zx + 7.4, 1.8, -7.6), _mat(Color("#a8946c"), 0.95), true)
	_box(Vector3(4.2, 0.26, 3.6), Vector3(zx + 7.4, 3.9, -7.6), _mat(Color("#5a4a3a"), 0.95), true)
	# ---- wash line: poles close to the camera, rope, clothes
	var lx0 := zx - 4.0
	var lx1 := zx + 3.8
	var line_z := -1.9
	for px in [lx0, lx1]:
		_cyl_p(self, 0.085, 0.105, 3.4, Vector3(px, 1.70, line_z), _mat(Color("#6b4a33"), 0.9), Vector3.ZERO, false, 10)
		_box(Vector3(0.72, 0.09, 0.09), Vector3(px, 3.38, line_z), _mat(Color("#6b4a33"), 0.9), false)
	_segment(Vector3(lx0, 3.32, line_z), Vector3(lx1, 3.32, line_z), 0.014, _mat(Color("#8a7a5a"), 0.9), false)
	# the smoking trousers (hero object), plus shirt and sheet
	var tr2 := _trousers_3d(lx0 + 1.90, 3.26, line_z + 0.12, 1.15)
	fx_vis.append({"items": [{"n": tr2}], "t0": 0.0, "t1": 999.0, "speed": 1.0, "phase": 0.0})
	var smoke2 := _halo_fx(Vector3(lx0 + 1.90, 2.8, line_z + 0.16), Vector2(1.6, 2.2), Color("#e8ecf2"), 0.0, "pulse", 1.1, 0.0)
	fx_vis.append({"items": [{"m": smoke2, "b": 0.26}], "t0": 10.0, "t1": 13.4, "speed": 1.6, "phase": 0.2})
	_shirt_prop(lx0 + 3.20, 3.26, line_z + 0.12, 0.95)
	_cloth_panel(lx1 - 2.95, 3.26, line_z + 0.12, 1.15, 1.95, Color("#f4f0e2"))
	_cloth_panel(lx1 - 4.30, 3.26, line_z + 0.12, 0.7, 0.55, Color("#e8c15a"))
	for gx in [lx0 + 1.90, lx0 + 3.20, lx1 - 2.95, lx1 - 4.30]:
		_box(Vector3(0.05, 0.18, 0.05), Vector3(gx, 3.24, line_z + 0.08), _mat(Color("#c9b48a"), 0.8), false)
	# laundry tub, basket, chopping block, bucket
	_cyl_p(self, 0.55, 0.46, 0.62, Vector3(zx - 2.9, 0.32, 0.6), _mat(Color("#8a8a92"), 0.55), Vector3.ZERO, true, 18)
	_box(Vector3(1.15, 0.62, 1.1), Vector3(zx + 1.4, 0.31, 0.5), _mat(Color("#9a7a4a"), 0.9), true)
	_cyl_p(self, 0.58, 0.58, 0.72, Vector3(zx + 2.9, 0.36, 0.9), _mat(Color("#6b4a33"), 0.9), Vector3.ZERO, true, 14)
	_cyl_p(self, 0.30, 0.24, 0.62, Vector3(zx - 1.2, 0.31, 1.4), _mat(Color("#9a9aa2"), 0.6), Vector3.ZERO, true, 16)
	# fence across the middle distance + tree
	for fx in range(-12, 13, 2):
		_cyl_p(self, 0.045, 0.055, 1.05, Vector3(zx + float(fx), 0.52, -3.4), _mat(Color("#8a7a5a"), 0.9), Vector3.ZERO, false, 6)
	_box(Vector3(26.0, 0.05, 0.05), Vector3(zx, 0.88, -3.4), _mat(Color("#8a7a5a"), 0.9), false)
	_box(Vector3(26.0, 0.05, 0.05), Vector3(zx, 0.58, -3.4), _mat(Color("#8a7a5a"), 0.9), false)
	# big tree right (trunk + round leaf clumps, no cones)
	_cyl_p(self, 0.18, 0.32, 5.4, Vector3(zx + 5.2, 2.7, -3.2), _mat(Color("#5a4030"), 0.95), Vector3.ZERO, true, 12)
	for cl in [[0.0, 6.0, 0.0, 2.3, "#3f6e36"], [-1.5, 5.3, 0.2, 1.7, "#487a3c"], [1.4, 5.4, 0.1, 1.8, "#3f6e36"], [-0.5, 6.9, -0.3, 1.5, "#4c8240"], [0.9, 6.7, 0.2, 1.4, "#487a3c"]]:
		_sphere_p(self, float(cl[3]), Vector3(zx + 5.2 + float(cl[0]), float(cl[1]), -3.2 + float(cl[2])), _mat(Color(str(cl[4])), 0.95), Vector3(1.0, 0.82, 0.9), true)
	# low round bushes along the fence line (spheres, flattened)
	for hx in range(-11, 12, 3):
		var br := 0.75 + 0.18 * float(((hx + 11) / 3) % 3)
		_sphere_p(self, br, Vector3(zx + float(hx), br * 0.45, -3.1), _mat(Color("#4f7a3c") if ((hx + 11) / 3) % 2 == 0 else Color("#58843f"), 0.95), Vector3(1.25, 0.72, 0.85), false)
	# morning light
	_omni(Vector3(zx - 2.0, 9.5, 6.0), Color("#fff0d2"), 1.7, 34.0, 0.9)
	_omni(Vector3(zx + 3.0, 3.0, -1.0), Color("#fff4dc"), 0.45, 12.0, 1.3)
	_floor_glow(Vector3(zx, 0, 0.4), Vector2(18.0, 12.0), Color(1.0, 0.94, 0.74, 0.14))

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
	_box(Vector3(52.0, 16.0, 0.4), Vector3(zx, 8.0, -18.0), _mat(Color("#a9cfd8"), 0.95), false)
	_box(Vector3(60.0, 22.0, 0.4), Vector3(zx, 11.0, -24.0), _mat(Color("#a8ccd8"), 0.95), false)
	_hill(zx - 17.0, -20.0, 15.0, 8.6, Color("#5b8750"))
	_hill(zx - 1.0, -21.0, 17.0, 9.8, Color("#67955a"))
	_hill(zx + 14.0, -20.0, 14.0, 8.0, Color("#57824c"))
	_hill(zx - 8.0, -15.0, 12.0, 6.4, Color("#6f9a60"))
	_hill(zx + 8.0, -15.5, 12.0, 6.8, Color("#74a065"))
	_box(Vector3(52.0, 0.06, 44.0), Vector3(zx, -0.03, 6.0), _mat(Color("#7f8f50"), 0.95), false)
	# pasture mounds for depth
	for m in [[-6.0, -6.5, 5.0], [5.5, -7.2, 4.2], [-1.5, -9.0, 5.6]]:
		_cyl_p(self, 0.1, float(m[2]), 1.6, Vector3(zx + float(m[0]), 0.6, float(m[1])), _mat(Color("#71854a"), 0.95), Vector3.ZERO, false, 3)
	# fence line
	for fx in range(-15, 16, 2):
		_cyl_p(self, 0.045, 0.055, 1.0, Vector3(zx + float(fx), 0.5, -4.4), _mat(Color("#8a7a5a"), 0.9), Vector3.ZERO, false, 6)
	_box(Vector3(30.0, 0.05, 0.05), Vector3(zx, 0.86, -4.4), _mat(Color("#8a7a5a"), 0.9), false)
	# ---- ragwort: dense clumps, big ones close to camera (foreground), smaller behind
	var k := 0
	for i in range(150):
		var gx := -13.0 + fmod(float(i) * 5.17, 26.0)
		var gz := -3.6 + fmod(float(i) * 3.71, 9.2)
		var sc := 0.8 + 0.45 * absf(sin(float(i) * 1.13))
		_ragwort(zx + gx, 0.0, gz, sc)
		k += 1
	for s in [[-3.4, 1.9, 1.9], [-1.2, 2.6, 2.2], [1.4, 2.2, 1.7], [3.6, 1.6, 1.5], [-4.6, 1.0, 1.4]]:
		_ragwort(zx + float(s[0]), 0.0, float(s[1]), float(s[2]))
	# cows grazing in the middle distance
	_cow_3d(zx - 4.4, -1.4, 0.5)
	_cow_3d(zx + 5.2, -2.2, 0.2)
	_cow_3d(zx + 1.2, -3.0, -0.3)
	# farmhouse far left
	_box(Vector3(5.4, 3.6, 4.2), Vector3(zx - 12.5, 1.8, -7.6), _mat(Color("#d3bc96"), 0.95), true)
	_box(Vector3(6.0, 0.34, 4.8), Vector3(zx - 12.5, 3.8, -7.6), _mat(Color("#6b4a33"), 0.92), true)
	# low warm sun + haze
	_omni(Vector3(zx - 4.0, 8.0, -12.0), Color("#ffd8a8"), 2.0, 34.0, 0.9)
	_omni(Vector3(zx + 3.0, 2.4, 3.0), Color("#fff0d0"), 0.55, 16.0, 1.4)
	_floor_glow(Vector3(zx, 0, 0.6), Vector2(26.0, 16.0), Color(1.0, 0.92, 0.58, 0.13))

func _ragwort(abs_x: float, y: float, cz: float, sc: float) -> void:
	var sm := _mat(Color("#5a8a3a"), 0.9)
	_cyl_p(self, 0.014 * sc, 0.016 * sc, 0.78 * sc, Vector3(abs_x, y + 0.39 * sc, cz), sm, Vector3.ZERO, false, 5)
	# flat-topped yellow head: a disc of florets (ragwort, not a daisy)
	_disc(abs_x, y + 0.84 * sc, cz, 0.26 * sc, Color("#e8b21e"), Color("#f2c020"), 0.06, 14)
	_cyl_p(self, 0.10 * sc, 0.10 * sc, 0.05 * sc, Vector3(abs_x, y + 0.88 * sc, cz), _mat(Color("#f7d040"), 0.8), Vector3.ZERO, false, 12)
	for a in [0.0, 1.05, 2.1, 3.14, 4.19, 5.24]:
		_box(Vector3(0.16 * sc, 0.04 * sc, 0.12 * sc), Vector3(abs_x + cos(a) * 0.20 * sc, y + 0.80 * sc, cz + sin(a) * 0.16 * sc), _mat(Color("#f2c020"), 0.85), false)
	_box(Vector3(0.30 * sc, 0.02, 0.12 * sc), Vector3(abs_x + 0.14 * sc, y + 0.34 * sc, cz), sm, false, Vector3(0, 0, 0.5))
	_box(Vector3(0.24 * sc, 0.02, 0.10 * sc), Vector3(abs_x - 0.12 * sc, y + 0.22 * sc, cz), sm, false, Vector3(0, 0, -0.5))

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
	for hb in [[-4.35, 0.55], [-3.05, 0.55], [-3.05, 1.65], [-4.35, 1.65], [3.95, 0.55]]:
		_box(Vector3(1.24, 1.04, 1.15), Vector3(zx + float(hb[0]), float(hb[1]), -3.55), _mat(Color("#c9b06a"), 0.95), true)
		_box(Vector3(1.28, 0.09, 1.19), Vector3(zx + float(hb[0]), float(hb[1]) + 0.42, -3.55), _mat(Color("#a88a50"), 0.95), false)
	# creamery sign on the back wall (between the posts)
	_panel(zx + 1.95, 4.02, 1.85, 0.80, Color("#4a3826"), Color("#c9a24a"))
	_label("MOLKEREI", Vector3(zx + 1.95, 4.10, ROOM_ZB + 0.22), Color(1.06, 0.94, 0.72), 34, 0.0060, 5, Color("#1a1208"))
	_label("TARANAKI · BUTTER & MILCH", Vector3(zx + 1.95, 3.78, ROOM_ZB + 0.22), Color(0.88, 0.82, 0.62), 15, 0.0034)
	# the long dairy counter with the churn row
	_counter(zx + 0.5, -2.75, 6.0, 1.3, 1.22, Color("#8a6a44"), Color("#cbb894"))
	for c in [[-2.1, 0.66], [-1.1, 0.86], [-0.1, 0.6], [1.0, 0.78], [2.1, 0.66]]:
		_churn(zx + float(c[0]), 1.24, -2.75, float(c[1]))
	# separator + milk cans on the floor
	_box(Vector3(1.2, 1.55, 0.95), Vector3(zx + 4.15, 1.72, -2.9), _mat(Color("#5f6f64"), 0.55, Color(0, 0, 0), 0.0, 0.35), true)
	_cyl_p(self, 0.38, 0.38, 0.52, Vector3(zx + 4.15, 2.62, -2.9), _mat(Color("#c9c2b2"), 0.4), Vector3.ZERO, true, 18)
	_halo_fx(Vector3(zx + 4.15, 2.76, -2.86), Vector2(1.2, 1.2), Color("#ffd8a0"), 0.22, "pulse", 1.5, 0.6)
	_churn(zx - 3.1, 0.0, -1.7, 1.05)
	_churn(zx - 2.2, 0.0, -1.5, 0.9)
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
	_ragwort(zx - 4.05, 2.55, ROOM_ZB + 0.12, 0.8)
	_ragwort(zx - 3.6, 2.95, ROOM_ZB + 0.12, 0.95)
	_ragwort(zx - 3.15, 2.5, ROOM_ZB + 0.12, 0.72)
	_label("VORHER", Vector3(zx - 2.35, 2.22, PZ + 0.16), Color(0.34, 0.30, 0.22), 14, 0.0027)
	_panel(zx + 2.35, 3.05, 1.90, 2.0, Color("#dbe3d0"), Color("#4f6a3a"))
	_label("DIE LÖSUNG", Vector3(zx + 2.35, 3.88, PZ + 0.16), Color(0.12, 0.24, 0.10), 24, 0.0032)
	_box(Vector3(0.66, 1.05, 0.10), Vector3(zx + 3.6, 3.35, ROOM_ZB + 0.14), _mat(Color("#4f8a4a"), 0.6), false)
	_box(Vector3(0.52, 0.18, 0.12), Vector3(zx + 3.6, 3.95, ROOM_ZB + 0.14), _mat(Color("#3a6a38"), 0.6), false)
	_label("CHLORAT", Vector3(zx + 2.35, 3.05, ROOM_ZB + 0.20), Color(0.10, 0.22, 0.08), 20, 0.0034)
	_label("SPRITZEN · 100%", Vector3(zx + 2.35, 2.32, PZ + 0.16), Color(0.22, 0.30, 0.16), 14, 0.0027)
	# the long counter the clerk stands behind
	_counter(zx, -2.55, 7.2, 1.5, 1.22, Color("#7a6a50"), Color("#cbb894"))
	_box(Vector3(2.4, 0.07, 1.1), Vector3(zx + 3.6, 1.26, -2.35), _mat(Color("#8a7a5a"), 0.8), false)
	for p in [[-2.6, 0.08], [-1.9, -0.04], [1.4, 0.05], [2.2, -0.03]]:
		_box(Vector3(0.56, 0.03, 0.72), Vector3(zx + float(p[0]), 1.28, -2.55 + float(p[1])), _mat(Color("#f4eedc"), 0.9), false)
	# filing cabinets behind at the edges + a map board
	_cabinet(zx - 4.85, -3.85, 1.5, 3.1, 0.85, Color("#7a6a50"))
	_cabinet(zx + 4.85, -3.85, 1.5, 3.1, 0.85, Color("#7a6a50"))
	_box(Vector3(0.10, 0.10, 0.06), Vector3(zx - 1.2, 2.2, PZ), _mat(Color("#2a2018"), 0.7), false)
	# fluorescent ceiling strip
	_box(Vector3(4.6, 0.10, 0.38), Vector3(zx, ROOM_H - 0.28, -1.9), _mat(Color("#f4fae8"), 0.4, Color("#eef8dc"), 1.4), false)
	_halo_fx(Vector3(zx, ROOM_H - 0.40, -1.9), Vector2(5.0, 1.5), Color("#f0fadc"), 0.16, "pulse", 1.0, 0.2)
	_omni(Vector3(zx, 5.2, -1.2), Color("#f0f6e4"), 1.6, 15.0, 1.15)
	_floor_glow(Vector3(zx, 0, -1.9), Vector2(11.0, 7.0), Color(1.0, 0.98, 0.82, 0.16))

# ---------------------------------------------------------------- zone 390: sprayed field at dawn
func _build_zone_390() -> void:
	var zx := 390.0
	_box(Vector3(56.0, 16.0, 0.4), Vector3(zx, 8.0, -18.0), _mat(Color("#c6d8de"), 0.95), false)
	_box(Vector3(64.0, 24.0, 0.4), Vector3(zx, 12.0, -26.0), _mat(Color("#cdd8de"), 0.95), false)
	_hill(zx - 18.0, -21.0, 16.0, 9.0, Color("#547f4c"))
	_hill(zx - 3.0, -22.0, 18.0, 10.4, Color("#5f8a56"))
	_hill(zx + 15.0, -21.0, 15.0, 8.4, Color("#4f7a48"))
	_hill(zx - 7.0, -16.0, 12.0, 6.6, Color("#6a9060"))
	_hill(zx + 9.0, -16.5, 13.0, 7.0, Color("#6f9664"))
	_box(Vector3(56.0, 0.06, 46.0), Vector3(zx, -0.03, 6.0), _mat(Color("#6f7f48"), 0.95), false)
	# crop rows receding into the dawn
	for row in range(12):
		var rz := -6.5 + float(row) * 1.75
		_box(Vector3(40.0, 0.05, 0.62), Vector3(zx, 0.02, rz), _mat(Color("#5f7040"), 0.95), false)
	# ---- the sprayer cart: timber chassis, copper tank, boom at the back, wheels
	var rig_x := zx + 1.6
	var wood := _mat(Color("#6b4a30"), 0.9)
	var metal := _mat(Color("#8a8f7a"), 0.55, Color(0, 0, 0), 0.0, 0.35)
	var tankm := _mat(Color("#9a7a3c"), 0.5, Color(0, 0, 0), 0.0, 0.4)
	_box(Vector3(3.3, 0.22, 1.9), Vector3(rig_x, 1.12, -1.4), wood, true)
	_cyl_p(self, 0.86, 0.86, 1.75, Vector3(rig_x, 2.10, -1.4), tankm, Vector3.ZERO, true, 22)
	_cylinder_lid(rig_x, 2.98, -1.4, 0.92, 0.10, metal)
	for hy in [1.55, 2.65]:
		_cyl_p(self, 0.885, 0.885, 0.09, Vector3(rig_x, hy, -1.4), metal, Vector3.ZERO, false, 22)
	_box(Vector3(0.5, 0.10, 0.5), Vector3(rig_x, 3.06, -1.4), metal, false)
	for wl in [-1.55, 1.55]:
		_cyl_p(self, 0.72, 0.72, 0.34, Vector3(rig_x + wl, 0.72, -1.4), _mat(Color("#2a2a2c"), 0.9), Vector3(0, 0, PI * 0.5), true, 20)
		_cyl_p(self, 0.26, 0.26, 0.38, Vector3(rig_x + wl, 0.72, -1.4), wood, Vector3(0, 0, PI * 0.5), false, 14)
	# boom across the back with drop pipes
	_box(Vector3(9.4, 0.11, 0.11), Vector3(rig_x, 1.24, -0.2), metal, false)
	for bx in range(-4, 5):
		_cyl_p(self, 0.05, 0.05, 0.46, Vector3(rig_x - 4.4 + (float(bx) + 4.0) * 1.1, 1.0, -0.2), _mat(Color("#c9c2b2"), 0.6), Vector3.ZERO, false, 6)
		_halo_fx(Vector3(rig_x - 4.4 + (float(bx) + 4.0) * 1.1, 0.78, -0.15), Vector2(1.3, 1.7), Color("#e0f0f6"), 0.13, "pulse", 1.25, float(bx))
	# mist sheets drifting downwind (additive halos)
	for i in range(7):
		_halo_fx(Vector3(rig_x - 5.2 + float(i) * 1.8, 0.95 + float(i % 3) * 0.28, 0.5 + float(i % 2) * 0.7), Vector2(4.0, 2.1), Color("#d8ecf4"), 0.08, "pulse", 0.72 + float(i) * 0.05, float(i))
	# dawn sun behind the hills + haze
	_omni(Vector3(zx - 7.0, 6.0, -13.0), Color("#ffb070"), 2.2, 36.0, 0.9)
	_omni(Vector3(zx + 3.0, 6.0, 3.0), Color("#cfe4f0"), 0.9, 22.0, 1.2)
	_halo_fx(Vector3(zx - 8.0, 6.4, -12.5), Vector2(9.0, 6.0), Color("#ffc890"), 0.18, "pulse", 0.5, 0.4)
	_floor_glow(Vector3(zx, 0, 1.0), Vector2(28.0, 16.0), Color(1.0, 0.72, 0.46, 0.14))

# ---------------------------------------------------------------- zone 420: village store
func _build_zone_420() -> void:
	var zx := 420.0
	var PZ := ROOM_ZB + 0.06
	_room(zx, Color("#d8c9a2"), Color("#8a6a44"), Color("#4a3826"), Color("#b09a72"), Color("#9a865e"))
	# timber storefront + counter sign
	_panel(zx, 4.72, 5.2, 0.92, Color("#4a3a2a"), Color("#c9a24a"))
	_label("SATTEL & SÄCKEL", Vector3(zx, 4.86, PZ + 0.16), Color(1.08, 0.96, 0.74), 46, 0.0072, 6, Color("#1a1208"))
	_label("LANDHANDEL · SEIT 1912", Vector3(zx, 4.44, PZ + 0.16), Color(0.90, 0.82, 0.62), 20, 0.0042)
	# shelves on both sides, packed with goods
	for sy in [4.30, 3.20, 2.10]:
		_shelf_row(zx, zx - 3.55, sy, 3.4, Color("#7a5a3c"), [Color("#c9a24a"), Color("#8a5a34"), Color("#5f7a4a"), Color("#b8403a"), Color("#7a8a9a")])
		_shelf_row(zx, zx + 3.55, sy, 3.4, Color("#7a5a3c"), [Color("#8a5a34"), Color("#c9a24a"), Color("#b8403a"), Color("#5f7a4a"), Color("#9a8a5a")])
	# grain sacks stacked on the floor
	for s in [[2.35, 0.55, -0.35], [3.35, 0.55, 0.15], [2.85, 1.50, -0.10], [4.30, 0.50, -0.55]]:
		_box(Vector3(1.0, 0.94, 0.86), Vector3(zx + float(s[0]), float(s[1]), -3.55 + float(s[2])), _mat(Color("#c9b48a"), 0.95), true)
		_box(Vector3(0.44, 0.04, 0.02), Vector3(zx + float(s[0]), float(s[1]) + 0.22, -3.10 + float(s[2])), _mat(Color("#7a5a34"), 0.9), false)
	# the long shop counter
	_counter(zx - 0.7, -2.45, 5.6, 1.35, 1.2, Color("#7a5a3c"), Color("#cbb894"))
	_cyl_p(self, 0.22, 0.26, 0.52, Vector3(zx - 2.1, 1.46, -2.35), _mat(Color("#c9a24a"), 0.45, Color(0, 0, 0), 0.0, 0.45), Vector3.ZERO, true, 16)
	_box(Vector3(0.9, 0.06, 0.7), Vector3(zx + 0.2, 1.24, -2.40), _mat(Color("#8a6a44"), 0.8), false)
	# a scale + a jar row on the counter
	_box(Vector3(0.52, 0.10, 0.42), Vector3(zx + 0.2, 1.32, -2.40), _mat(Color("#5f6f64"), 0.6, Color(0, 0, 0), 0.0, 0.35), false)
	_disc(zx + 0.2, 1.42, -2.40, 0.20, Color("#d9d2c0"), Color(0, 0, 0), 0.0, 20)
	# the window with ragwort outside (the ending callback)
	_window(zx, zx + 4.35, 3.85, 1.7, 1.95, Color("#6a5236"), Color("#dbeeb4"), Color("#8a6a44"))
	_ragwort(zx + 4.15, 3.15, ROOM_ZB + 0.16, 0.62)
	_ragwort(zx + 4.60, 3.20, ROOM_ZB + 0.16, 0.5)
	_lamp_ceiling(zx, zx - 2.6, -1.7, Color("#ffd8a0"), 0.28)
	_lamp_ceiling(zx, zx + 2.4, -1.9, Color("#ffd8a0"), 0.28)
	_omni(Vector3(zx - 0.4, 5.0, -1.5), Color("#ffdcae"), 1.5, 15.0, 1.15)
	_floor_glow(Vector3(zx, 0, -1.6), Vector2(13.0, 8.0), Color(1.0, 0.80, 0.52, 0.18))
	_floor_glow(Vector3(zx + 4.0, 0, -3.0), Vector2(3.0, 3.4), Color(0.80, 0.94, 0.50, 0.14))
