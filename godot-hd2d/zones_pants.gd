# ================================================================ PANTS HD-2D zones (x = 240 .. 420)
# The Exploding Trousers (1930s New Zealand): farmhouse parlour, wash line yard, ragwort pasture,
# cowshed dairy, government office, sprayed field, packing/general store.
# Every set is deterministic in t (pure function of the frame) so the render can be sharded.

# ---------------------------------------------------------------- zone 240: farmhouse parlour (explosion in the stove corner)
func _build_zone_240() -> void:
	var zx := 240.0
	var PZ := -4.38
	_tile_floor(zx, Color("#b09a72"), Color("#6f5a3c"), Color("#9c8760"), 10, 8, 0.55, 0.45)
	_wall_shell(zx, Color("#d9c9a6"), Color("#7a5a3e"), Color("#4e382a"))
	# patterned wall paper strips (warm 1930s parlour)
	for px in [-5.4, -3.6, 3.6, 5.4]:
		_box(Vector3(0.06, 6.9, 0.02), Vector3(zx + px, 3.6, -4.60), _mat(Color("#c9b48a"), 0.9), false)
	# framed picture + wall clock
	_panel(zx - 4.6, 4.9, 1.5, 1.15, Color("#4a3a2a"), Color("#c9a24a"), -4.56, 0.04)
	_label("FAMILIE", Vector3(zx - 4.6, 4.9, PZ), Color(0.92, 0.86, 0.72), 26, 0.0034, 3, Color("#1a1208"))
	_disc(zx + 4.55, 4.95, -4.47, 0.66, Color("#efe6cf"), Color(0, 0, 0), 0.0, 40)
	_disc(zx + 4.55, 4.95, -4.43, 0.58, Color("#f7f0de"), Color(0, 0, 0), 0.0, 40)
	_box(Vector3(0.05, 0.36, 0.02), Vector3(zx + 4.55, 5.10, -4.41), _mat(Color("#1e1610"), 0.6), false)
	_box(Vector3(0.30, 0.05, 0.02), Vector3(zx + 4.68, 4.95, -4.41), _mat(Color("#1e1610"), 0.6), false)
	# ---- the stove wall (left) with a glowing firebox
	_box(Vector3(1.5, 2.1, 0.9), Vector3(zx - 5.9, 1.05, -3.9), _mat(Color("#3a3a44"), 0.7, Color(0, 0, 0), 0.0, 0.4), true)
	_box(Vector3(1.62, 0.12, 1.0), Vector3(zx - 5.9, 2.16, -3.9), _mat(Color("#22222a"), 0.6), false)
	_box(Vector3(0.52, 0.36, 0.05), Vector3(zx - 5.9, 0.72, -3.42), _mat(Color("#ff7a2e"), 0.35, Color("#ff7a2e"), 2.2), false)
	_halo_fx(Vector3(zx - 5.9, 0.72, -3.36), Vector2(1.6, 1.2), Color("#ff9a44"), 0.34, "pulse", 2.6, 0.4)
	_pole_chimney(zx - 5.9, -3.9)
	# firewood basket
	_box(Vector3(0.9, 0.5, 0.6), Vector3(zx - 4.55, 0.25, -3.2), _mat(Color("#8a6a44"), 0.85), true)
	for lx in [-0.28, 0.0, 0.28]:
		_cyl_p(self, 0.09, 0.09, 0.8, Vector3(zx - 4.55 + lx, 0.58, -3.2), _mat(Color("#6b4a30"), 0.9), Vector3(0, 0, PI * 0.5), false, 10)
	# ---- wall: trousers on a peg, smoking (fx_vis window) + explosion puff
	_box(Vector3(0.7, 0.05, 0.03), Vector3(zx + 2.4, 3.4, -4.56), _mat(Color("#3a2a1a"), 0.8), false)
	var tr := _trousers_3d(zx + 2.4, 3.4, -4.42, 1.15)
	fx_vis.append({"items": [{"n": tr}], "t0": 0.0, "t1": 999.0, "speed": 1.0, "phase": 0.0})
	# ---- wash line indoors? no: the line lives in the yard set. Here: the armchair + side table
	_box(Vector3(1.5, 0.9, 1.1), Vector3(zx + 4.6, 0.9, -1.2), _mat(Color("#7a3f34"), 0.92), true)
	_box(Vector3(1.5, 0.6, 0.35), Vector3(zx + 4.6, 1.5, -1.6), _mat(Color("#8a4a3c"), 0.92), true)
	_box(Vector3(1.7, 0.5, 1.2), Vector3(zx + 4.6, 0.42, -1.3), _mat(Color("#8a4a3c"), 0.92), true)
	_box(Vector3(0.9, 0.5, 0.6), Vector3(zx + 2.9, 0.5, -1.1), _mat(Color("#8a6a44"), 0.85), true)
	_cyl_p(self, 0.12, 0.14, 0.24, Vector3(zx + 2.9, 0.68, -1.1), _mat(Color("#c9a24a"), 0.4), Vector3.ZERO, false, 14)
	_halo_fx(Vector3(zx + 2.9, 0.88, -1.1), Vector2(0.9, 0.9), Color("#ffcf80"), 0.22, "pulse", 1.7, 0.8)
	# floor rug
	_box(Vector3(4.6, 0.03, 3.2), Vector3(zx + 1.0, 0.015, -1.4), _mat(Color("#8a3030"), 0.95), false)
	_box(Vector3(4.0, 0.035, 2.6), Vector3(zx + 1.0, 0.02, -1.4), _mat(Color("#c9a24a"), 0.95), false)
	_box(Vector3(3.4, 0.045, 2.0), Vector3(zx + 1.0, 0.025, -1.4), _mat(Color("#7a2a2a"), 0.95), false)
	# windows: two, warm daylight + rain streaks
	for wx in [-3.4, 3.3]:
		_panel(zx + wx, 3.9, 1.9, 2.3, Color("#0d1b2a"), Color("#6a5236"), -4.56, 0.07)
		_box(Vector3(1.66, 2.06, 0.05), Vector3(zx + wx, 3.9, -4.47), _mat(Color("#a8c8d8"), 0.2, Color("#9fd0e8"), 0.55), false)
		_box(Vector3(0.05, 2.06, 0.03), Vector3(zx + wx, 3.9, -4.43), _mat(Color("#6a5236"), 0.7), false)
		_box(Vector3(1.66, 0.05, 0.03), Vector3(zx + wx, 3.9, -4.43), _mat(Color("#6a5236"), 0.7), false)
		_box(Vector3(2.0, 0.10, 0.26), Vector3(zx + wx, 2.72, -4.48), _mat(Color("#7a5a3e"), 0.8), false)
	# overhead lamp + warm pools
	_pendant(zx + 0.6, 6.1, -1.6, Color("#ffcf8a"), 0.26, 1.0)
	_omni(Vector3(zx + 0.6, 5.2, -1.2), Color("#ffd8a0"), 1.35, 12.0, 1.2)
	_floor_glow(Vector3(zx - 5.0, 0, -2.6), Vector2(3.6, 3.4), Color(1.0, 0.55, 0.20, 0.30))
	_floor_glow(Vector3(zx + 1.0, 0, -1.4), Vector2(6.4, 5.2), Color(1.0, 0.72, 0.40, 0.18))
	_floor_glow(Vector3(zx + 2.4, 0, -4.0), Vector2(2.2, 2.0), Color(0.9, 0.4, 0.25, 0.18))

func _pole_chimney(abs_x: float, cz: float) -> void:
	_cyl_p(self, 0.16, 0.18, 1.4, Vector3(abs_x, 2.9, cz), _mat(Color("#2a2a30"), 0.8), Vector3.ZERO, false, 12)

# a hanging pair of trousers in 3D (a flat cut-out reads best at film distance)
func _trousers_3d(abs_x: float, top_y: float, cz: float, sc: float) -> MeshInstance3D:
	var q := QuadMesh.new()
	q.size = Vector2(0.62, 0.86) * sc
	var m := StandardMaterial3D.new()
	m.albedo_color = Color("#5f74a8")
	m.roughness = 0.9
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	q.material = m
	var mi := MeshInstance3D.new()
	mi.mesh = q
	mi.position = Vector3(abs_x, top_y - 0.45 * sc, cz)
	add_child(mi)
	return mi

# ---------------------------------------------------------------- zone 270: wash line yard (outdoors, hills behind)
func _build_zone_270() -> void:
	var zx := 270.0
	var PZ := -4.38
	# outdoor ground: grass + a dirt path
	_box(Vector3(26.0, 0.06, 26.0), Vector3(zx, -0.03, 2.0), _mat(Color("#7b8a4a"), 0.95), false)
	var dirt := _tile_tex(Color("#8a6e48"), Color("#6b5236"), Color("#9c7e54"), 12, 12)
	var dm := StandardMaterial3D.new()
	dm.albedo_texture = dirt
	dm.albedo_color = Color("#c9b48a")
	dm.roughness = 0.95
	dm.uv1_scale = Vector3(3, 3, 1)
	var dmi := MeshInstance3D.new()
	var dpm := PlaneMesh.new()
	dpm.size = Vector2(7.0, 26.0)
	dmi.mesh = dpm
	dmi.material_override = dm
	dmi.position = Vector3(zx, 0.02, 0.5)
	add_child(dmi)
	# far hills + sky backdrop (a big painted plane reads as NZ pasture hills)
	_box(Vector3(30.0, 10.0, 0.4), Vector3(zx, 5.0, -12.5), _mat(Color("#8fb6c4"), 0.95), false)
	for hh in [[-8.0, 4.4, 7.5, Color("#6e9a5e")], [-2.0, 5.2, 9.0, Color("#5f8a52")], [5.0, 4.6, 8.0, Color("#6e9a5e")], [10.0, 5.4, 9.5, Color("#5f8a52")]]:
		_cyl_p(self, 0.1, float(hh[2]), 3.4, Vector3(zx + float(hh[0]), 1.6, -10.2), _mat(hh[3], 0.95), Vector3.ZERO, false, 3)
	# farmhouse wall on the left (porch) + a shed on the right
	_box(Vector3(6.0, 6.0, 0.6), Vector3(zx - 7.4, 3.0, -6.6), _mat(Color("#c9b490"), 0.94), true)
	_box(Vector3(6.4, 0.3, 1.4), Vector3(zx - 7.4, 6.1, -6.2), _mat(Color("#6b4a33"), 0.9), false)
	for wx in [-9.2, -6.4, -5.0]:
		_box(Vector3(1.0, 1.2, 0.05), Vector3(zx + wx, 3.8, -6.28), _mat(Color("#9fd0e8"), 0.2, Color("#9fd0e8"), 0.7), false)
	_box(Vector3(0.9, 2.1, 0.08), Vector3(zx - 7.6, 1.05, -6.27), _mat(Color("#7a5030"), 0.9), false)
	_box(Vector3(3.0, 3.2, 2.6), Vector3(zx + 7.6, 1.6, -6.2), _mat(Color("#9a8a6a"), 0.95), true)
	_box(Vector3(3.4, 0.24, 3.0), Vector3(zx + 7.6, 3.3, -6.2), _mat(Color("#5a4a3a"), 0.95), false)
	_box(Vector3(1.4, 2.0, 0.08), Vector3(zx + 7.6, 1.0, -4.86), _mat(Color("#6b5a44"), 0.9), false)
	# ---- THE wash line: two poles + rope + pegged trousers, shirts, sheets
	var lx0 := zx - 4.6
	var lx1 := zx + 4.4
	for px in [lx0, lx1]:
		_cyl_p(self, 0.07, 0.09, 4.6, Vector3(px, 2.3, -2.6), _mat(Color("#6b4a33"), 0.9), Vector3.ZERO, false, 10)
		_box(Vector3(0.5, 0.07, 0.07), Vector3(px, 4.55, -2.6), _mat(Color("#6b4a33"), 0.9), false)
	_segment(Vector3(lx0, 4.5, -2.6), Vector3(lx1, 4.5, -2.6), 0.014, _mat(Color("#8a7a5a"), 0.9), false)
	# pegs
	for gx in [lx0 + 1.3, lx0 + 3.2, lx1 - 1.2]:
		_box(Vector3(0.05, 0.16, 0.05), Vector3(gx, 4.44, -2.6), _mat(Color("#c9b48a"), 0.8), false)
	# trousers hanging (one smoking: halo + flicker window)
	var t1 := _cloth_panel(lx0 + 1.35, 4.36, -2.62, 1.35, 1.05, Color("#5f74a8"))
	var t2 := _cloth_panel(lx0 + 3.1, 4.36, -2.62, 1.05, 0.8, Color("#c9b09a"))
	var t3 := _cloth_panel(lx1 - 1.1, 4.36, -2.62, 1.25, 1.5, Color("#e8e2d4"))
	_halo_fx(Vector3(lx0 + 1.35, 3.7, -2.5), Vector2(1.5, 1.5), Color("#ffd8a0"), 0.24, "pulse", 2.2, 0.2)
	# smoke wisp on the hanger (vis window: shot 6)
	var sm := _halo_fx(Vector3(lx0 + 1.35, 4.9, -2.55), Vector2(1.4, 2.6), Color("#e8e8ee"), 0.20, "static", 0.0, 0.0)
	fx_vis.append({"items": [{"m": sm, "b": 0.22}], "t0": 10.0, "t1": 13.2, "speed": 2.0, "phase": 0.0})
	# baskets, bucket, chopping block
	_box(Vector3(1.1, 0.6, 1.1), Vector3(zx + 0.3, 0.3, -3.4), _mat(Color("#8a6a44"), 0.9), true)
	_cyl_p(self, 0.32, 0.26, 0.7, Vector3(zx + 2.0, 0.35, -3.5), _mat(Color("#8a8a92"), 0.6), Vector3.ZERO, true, 16)
	_cyl_p(self, 0.55, 0.55, 0.7, Vector3(zx - 3.0, 0.35, -3.2), _mat(Color("#6b4a33"), 0.9), Vector3.ZERO, true, 14)
	# the yard tree + fence
	_cyl_p(self, 0.16, 0.26, 4.8, Vector3(zx + 5.2, 2.4, -1.6), _mat(Color("#5a4030"), 0.95), Vector3.ZERO, false, 10)
	_cyl_p(self, 0.02, 2.6, 2.4, Vector3(zx + 5.2, 5.2, -1.6), _mat(Color("#4a7a40"), 0.95), Vector3.ZERO, false, 12)
	for fx in [-4.0, -1.0, 2.0]:
		_cyl_p(self, 0.05, 0.06, 1.1, Vector3(zx + fx, 0.55, 1.6), _mat(Color("#8a7a5a"), 0.9), Vector3.ZERO, false, 8)
	_box(Vector3(9.0, 0.06, 0.06), Vector3(zx - 1.0, 0.95, 1.6), _mat(Color("#8a7a5a"), 0.9), false)
	# daylight
	_omni(Vector3(zx, 9.0, 2.0), Color("#dbe8ff"), 1.5, 26.0, 1.0)
	_floor_glow(Vector3(zx, 0, -2.0), Vector2(14.0, 8.0), Color(1.0, 0.94, 0.78, 0.16))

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

# ---------------------------------------------------------------- zone 300: ragwort pasture (yellow flowers, cows)
func _build_zone_300() -> void:
	var zx := 300.0
	# wide pasture ground
	_box(Vector3(34.0, 0.06, 30.0), Vector3(zx, -0.03, 3.0), _mat(Color("#7f8f50"), 0.95), false)
	# rolling hills as flat planes behind, then the sky
	_box(Vector3(40.0, 14.0, 0.4), Vector3(zx, 7.0, -14.0), _mat(Color("#9cc4d4"), 0.95), false)
	for hh in [[-12.0, 3.6, 12.0, Color("#5f8a52")], [-4.0, 4.6, 14.0, Color("#6e9a5e")], [5.0, 4.0, 13.0, Color("#5f8a52")], [12.0, 4.8, 15.0, Color("#55804a")]]:
		_cyl_p(self, 0.1, float(hh[2]), 4.4, Vector3(zx + float(hh[0]), 2.2, -11.5), _mat(hh[3], 0.95), Vector3.ZERO, false, 3)
	# fence line across the pasture
	for fx in range(-14, 15, 2):
		_cyl_p(self, 0.045, 0.055, 1.0, Vector3(zx + float(fx), 0.5, -7.2), _mat(Color("#8a7a5a"), 0.9), Vector3.ZERO, false, 6)
	_box(Vector3(28.0, 0.05, 0.05), Vector3(zx, 0.85, -7.2), _mat(Color("#8a7a5a"), 0.9), false)
	# ---- ragwort field: MANY yellow flower clumps (the villain of the story)
	var spots := []
	for i in range(64):
		var gx := -13.0 + fmod(float(i) * 5.17, 26.0)
		var gz := -3.2 + fmod(float(i) * 3.71, 9.4)
		spots.append([gx, gz])
	for s in spots:
		_ragwort(zx + float(s[0]), 0.0, float(s[1]), 0.85 + 0.35 * absf(sin(float(s[0]) * 1.7 + float(s[1]) * 2.3)))
	# a few big foreground clumps near the camera lane
	for s in [[-1.6, 1.4], [1.2, 2.0], [-3.4, 0.6]]:
		_ragwort(zx + float(s[0]), 0.0, float(s[1]), 1.45)
	# ---- cows grazing (2)
	_cow_3d(zx - 4.6, 0.9, 0.6)
	_cow_3d(zx + 5.4, 0.9, 0.2)
	# farmhouse far left, tiny
	_box(Vector3(5.0, 3.4, 4.0), Vector3(zx - 12.0, 1.7, -6.0), _mat(Color("#c9b490"), 0.95), true)
	_box(Vector3(5.6, 0.4, 4.6), Vector3(zx - 12.0, 3.6, -6.0), _mat(Color("#6b4a33"), 0.9), true)
	# sunlight, haze + drifting motes
	_omni(Vector3(zx, 10.0, 4.0), Color("#fff0cc"), 1.6, 34.0, 1.0)
	_floor_glow(Vector3(zx, 0, 0.0), Vector2(20.0, 14.0), Color(1.0, 0.92, 0.60, 0.14))

func _ragwort(abs_x: float, y: float, cz: float, sc: float) -> void:
	var m := _mat(Color("#e8b21e"), 0.8, Color("#c98a10"), 0.10)
	var sm := _mat(Color("#5a8a3a"), 0.9)
	# stem
	_cyl_p(self, 0.012 * sc, 0.014 * sc, 0.66 * sc, Vector3(abs_x, y + 0.33 * sc, cz), sm, Vector3.ZERO, false, 5)
	# five-petal head (flat disc + tiny centre)
	_disc(abs_x, y + 0.72 * sc, cz, 0.20 * sc, Color("#f2c020"), Color("#f2c020"), 0.05, 12)
	_cyl_p(self, 0.06 * sc, 0.06 * sc, 0.05 * sc, Vector3(abs_x, y + 0.76 * sc, cz), _mat(Color("#a8700c"), 0.8), Vector3.ZERO, false, 8)
	# couple of leaves
	_box(Vector3(0.26 * sc, 0.02, 0.10 * sc), Vector3(abs_x + 0.12 * sc, y + 0.30 * sc, cz), sm, false, Vector3(0, 0, 0.5))
	_box(Vector3(0.22 * sc, 0.02, 0.09 * sc), Vector3(abs_x - 0.11 * sc, y + 0.20 * sc, cz), sm, false, Vector3(0, 0, -0.5))

func _cow_3d(abs_x: float, cz: float, yaw: float) -> void:
	var piv := Node3D.new()
	piv.position = Vector3(abs_x, 0, cz)
	piv.rotation.y = yaw
	add_child(piv)
	var body := _mat(Color("#f2ece0"), 0.85)
	var dark := _mat(Color("#3a3230"), 0.85)
	_box_p(piv, Vector3(1.9, 1.05, 0.85), Vector3(0, 1.25, 0), body, true)
	_box_p(piv, Vector3(0.62, 0.62, 0.62), Vector3(1.05, 1.5, 0), body, true)
	_box_p(piv, Vector3(0.42, 0.32, 0.34), Vector3(1.42, 1.32, 0), _mat(Color("#e0b8b8"), 0.8), false)
	for lx in [-0.7, 0.7]:
		for lz in [-0.28, 0.28]:
			_cyl_p(piv, 0.09, 0.09, 1.2, Vector3(lx, 0.6, lz), dark, Vector3.ZERO, true, 8)
	_box_p(piv, Vector3(0.5, 0.25, 0.16), Vector3(-1.0, 1.5, 0), dark, false)
	for hx in [0.85, 1.0]:
		_cyl_p(piv, 0.03, 0.03, 0.22, Vector3(hx, 1.85, 0.2), _mat(Color("#e8e2d4"), 0.8), Vector3(0, 0, 0.3), false, 6)
	# patches
	for p in [[-0.45, 1.35], [0.25, 1.10], [0.62, 1.45], [-0.9, 1.5]]:
		_box_p(piv, Vector3(0.5, 0.38, 0.02), Vector3(float(p[0]), float(p[1]), 0.44), dark, false)
	_floor_glow(Vector3(abs_x, 0, cz), Vector2(2.4, 1.6), Color(0.1, 0.1, 0.05, 0.22))

# ---------------------------------------------------------------- zone 330: cowshed / dairy interior
func _build_zone_330() -> void:
	var zx := 330.0
	var PZ := -4.38
	_box(Vector3(16.0, 0.06, 16.0), Vector3(zx, -0.03, -0.6), _mat(Color("#8a6e48"), 0.95), false)
	_wall_shell(zx, Color("#b9a487"), Color("#7a6248"), Color("#4e3a2a"))
	# hay bales along the wall
	for hb in [[-5.4, 0.55], [-4.0, 0.55], [-4.0, 1.65], [4.2, 0.55], [5.6, 0.55]]:
		_box(Vector3(1.3, 1.05, 1.1), Vector3(zx + float(hb[0]), float(hb[1]), -3.7), _mat(Color("#c9b06a"), 0.95), true)
		_box(Vector3(1.34, 0.09, 1.14), Vector3(zx + float(hb[0]), float(hb[1]) + 0.42, -3.7), _mat(Color("#a88a50"), 0.95), false)
	# wooden beams
	_box(Vector3(16.0, 0.28, 0.28), Vector3(zx, 6.5, -4.5), _mat(Color("#5a4230"), 0.95), false)
	for px in [-5.5, 0.0, 5.5]:
		_box(Vector3(0.26, 6.0, 0.30), Vector3(zx + px, 3.1, -4.55), _mat(Color("#5a4230"), 0.95), false)
	# dairy counter: wood + the milk churn row + pails
	_counter(zx + 0.4, -2.9, 5.2, 1.2, 1.25, Color("#8a6a44"), Color("#c9b48a"))
	for c in [[-1.5, 0.62], [-0.4, 0.8], [0.8, 0.55], [1.9, 0.72]]:
		_churn(zx + float(c[0]), 1.30, -2.9, float(c[1]))
	# separator machine on the right
	_box(Vector3(1.1, 1.5, 0.9), Vector3(zx + 4.6, 1.7, -2.6), _mat(Color("#5f6f64"), 0.6, Color(0, 0, 0), 0.0, 0.3), true)
	_cyl_p(self, 0.34, 0.34, 0.5, Vector3(zx + 4.6, 2.6, -2.6), _mat(Color("#c9c2b2"), 0.4), Vector3.ZERO, true, 18)
	_halo_fx(Vector3(zx + 4.6, 2.72, -2.55), Vector2(1.0, 1.0), Color("#ffd8a0"), 0.20, "pulse", 1.6, 0.6)
	# milk can + stool near the front
	_churn(zx - 3.0, 0.0, -1.6, 1.0)
	_box(Vector3(0.6, 0.1, 0.5), Vector3(zx + 2.2, 0.5, -1.8), _mat(Color("#8a6a44"), 0.95), true)
	for lx in [-0.22, 0.22]:
		_cyl_p(self, 0.04, 0.04, 0.5, Vector3(zx + 2.2 + lx, 0.25, -1.8), _mat(Color("#6b5236"), 0.9), Vector3.ZERO, false, 6)
	# hanging bulbs + warm pools
	_pendant(zx - 2.0, 5.6, -2.0, Color("#ffd8a0"), 0.24, 0.9)
	_pendant(zx + 2.6, 5.6, -2.2, Color("#ffd8a0"), 0.24, 0.9)
	_omni(Vector3(zx, 5.0, -2.4), Color("#ffdcae"), 1.3, 14.0, 1.25)
	_floor_glow(Vector3(zx, 0, -2.0), Vector2(10.0, 6.0), Color(1.0, 0.80, 0.50, 0.20))
	# window with daylight on the left
	_panel(zx - 5.6, 3.9, 1.8, 2.0, Color("#0d1b2a"), Color("#6a5236"), -4.56, 0.07)
	_box(Vector3(1.56, 1.76, 0.05), Vector3(zx - 5.6, 3.9, -4.47), _mat(Color("#a8c8d8"), 0.2, Color("#b8e0f0"), 0.6), false)
	# cobwebs / dust motes feel
	_halo_fx(Vector3(zx, 4.2, -3.6), Vector2(6.0, 2.4), Color("#ffe8c0"), 0.06, "pulse", 0.9, 0.2)

func _churn(abs_x: float, base_y: float, cz: float, sc: float) -> void:
	var m := _mat(Color("#b8c4cc"), 0.45, Color(0, 0, 0), 0.0, 0.35, 0.6)
	_cyl_p(self, 0.30 * sc, 0.34 * sc, 0.78 * sc, Vector3(abs_x, base_y + 0.39 * sc, cz), m, Vector3.ZERO, true, 18)
	_cyl_p(self, 0.32 * sc, 0.30 * sc, 0.12 * sc, Vector3(abs_x, base_y + 0.84 * sc, cz), _mat(Color("#8a9aa2"), 0.5), Vector3.ZERO, true, 18)
	_cyl_p(self, 0.06 * sc, 0.06 * sc, 0.10 * sc, Vector3(abs_x, base_y + 0.95 * sc, cz), _mat(Color("#6b7a82"), 0.5), Vector3.ZERO, false, 8)
	_box(Vector3(0.34 * sc, 0.03, 0.03), Vector3(abs_x, base_y + 0.62 * sc, cz + 0.30 * sc), _mat(Color("#8a9aa2"), 0.5), false)

# ---------------------------------------------------------------- zone 360: government office (the "we have a solution" room)
func _build_zone_360() -> void:
	var zx := 360.0
	var PZ := -4.38
	_tile_floor(zx, Color("#c2c4b4"), Color("#8a8c76"), Color("#aaac9c"), 10, 10, 0.30, 0.7)
	_wall_shell(zx, Color("#d8dccb"), Color("#a8ae94"), Color("#5f6650"))
	# panelled wainscot
	_box(Vector3(16.0, 1.5, 0.06), Vector3(zx, 0.75, -4.60), _mat(Color("#7a6a50"), 0.9), false)
	for px in range(-7, 8, 2):
		_box(Vector3(0.06, 1.4, 0.04), Vector3(zx + float(px), 0.75, -4.56), _mat(Color("#5f523c"), 0.9), false)
	# sign: agriculture department
	_panel(zx, 5.45, 5.2, 0.86, Color("#2f3a2e"), Color("#c9a24a"))
	_label("LANDWIRTSCHAFT", Vector3(zx, 5.55, PZ), Color(1.04, 0.98, 0.80), 46, 0.0040, 5, Color("#12180e"))
	_label("ABTEILUNG UNKRAUTBEKÄMPFUNG · 1936", Vector3(zx, 5.20, PZ), Color(0.80, 0.80, 0.62), 17, 0.0031)
	# a big chart: ragwort before/after + a sprayer diagram
	_panel(zx - 3.9, 3.5, 2.6, 2.6, Color("#efe8d2"), Color("#8a7654"))
	_label("RAGWORT", Vector3(zx - 3.9, 4.50, PZ), Color(0.14, 0.12, 0.10), 30, 0.0036)
	_ragwort(zx - 4.4, 2.3, -4.32, 0.85)
	_ragwort(zx - 3.9, 2.9, -4.32, 1.0)
	_ragwort(zx - 3.3, 2.2, -4.32, 0.75)
	_label("VORHER · NACHHER", Vector3(zx - 3.9, 2.18, PZ), Color(0.34, 0.30, 0.22), 16, 0.0030)
	# second panel: the "solution" can
	_panel(zx + 3.9, 3.55, 2.4, 2.5, Color("#dbe3d0"), Color("#4f6a3a"))
	_label("DIE LÖSUNG", Vector3(zx + 3.9, 4.58, PZ), Color(0.12, 0.24, 0.10), 30, 0.0036)
	_box(Vector3(0.62, 1.0, 0.10), Vector3(zx + 3.9, 3.55, -4.34), _mat(Color("#4f8a4a"), 0.6), false)
	_box(Vector3(0.5, 0.18, 0.12), Vector3(zx + 3.9, 4.12, -4.34), _mat(Color("#3a6a38"), 0.6), false)
	_label("CHLORAT", Vector3(zx + 3.9, 3.55, -4.28), Color(0.94, 0.94, 0.84), 20, 0.0032, 2, Color("#0c1c0a"))
	_label("SPRITZEN · 100% WIRKSAM", Vector3(zx + 3.9, 2.72, PZ), Color(0.22, 0.30, 0.16), 15, 0.0030)
	# the clerk's desk (long counter) + map table
	_counter(zx, -2.6, 6.6, 1.4, 1.25, Color("#7a6a50"), Color("#c9b48a"))
	_box(Vector3(1.9, 0.09, 1.0), Vector3(zx + 3.4, 1.28, -2.4), _mat(Color("#8a7a5a"), 0.8), false)
	# papers + ledgers on the counter
	for p in [[-2.4, 0.1], [-1.7, -0.05], [2.1, 0.06]]:
		_box(Vector3(0.5, 0.03, 0.66), Vector3(zx + float(p[0]), 1.30, -2.6 + float(p[1])), _mat(Color("#f2ecdc"), 0.9), false)
	# tall cabinets behind
	for cx in [-6.4, 6.4]:
		_cabinet(zx + cx, -3.9, 1.7, 3.0, 0.9, Color("#7a6a50"))
	# lamps + daylight
	_box(Vector3(4.2, 0.10, 0.40), Vector3(zx, 6.4, -1.6), _mat(Color("#f0f4e8"), 0.4, Color("#e8f0d8"), 1.2), false)
	_halo_fx(Vector3(zx, 6.3, -1.5), Vector2(4.6, 1.4), Color("#e8f4dc"), 0.18, "pulse", 1.1, 0.2)
	_omni(Vector3(zx, 5.4, -0.8), Color("#eef4e4"), 1.4, 14.0, 1.2)
	_floor_glow(Vector3(zx, 0, -1.8), Vector2(10.0, 6.0), Color(1.0, 0.96, 0.78, 0.18))

# ---------------------------------------------------------------- zone 390: sprayed field at dawn (sprayer machine)
func _build_zone_390() -> void:
	var zx := 390.0
	# field rows receding
	_box(Vector3(40.0, 0.06, 34.0), Vector3(zx, -0.03, 4.0), _mat(Color("#6f7f48"), 0.95), false)
	_box(Vector3(46.0, 16.0, 0.4), Vector3(zx, 8.0, -15.0), _mat(Color("#c8d8dc"), 0.95), false)
	for row in range(9):
		var rz := -8.0 + float(row) * 1.9
		_box(Vector3(34.0, 0.05, 0.7), Vector3(zx, 0.02, rz), _mat(Color("#5f7040"), 0.95), false)
	# mist drift bands (additive quads)
	for i in range(7):
		_halo_fx(Vector3(zx - 8.0 + float(i) * 2.6, 1.1 + float(i % 3) * 0.4, -2.0 + float(i % 4) * 1.4), Vector2(5.0, 2.2), Color("#cfe8f0"), 0.10, "pulse", 0.7 + float(i) * 0.05, float(i))
	# ---- the sprayer rig: tank + boom + nozzles + wheels
	var rig_x := zx + 1.6
	_box(Vector3(3.6, 1.7, 1.9), Vector3(rig_x, 1.9, -1.0), _mat(Color("#5f6a4a"), 0.7, Color(0, 0, 0), 0.0, 0.3), true)
	_cyl_p(self, 0.85, 0.85, 2.4, Vector3(rig_x, 2.9, -1.0), _mat(Color("#7a8460"), 0.6, Color(0, 0, 0), 0.0, 0.3), Vector3.ZERO, true, 18)
	_box(Vector3(3.8, 0.12, 2.0), Vector3(rig_x, 4.16, -1.0), _mat(Color("#3f4a36"), 0.7), false)
	# boom arms
	_box(Vector3(11.0, 0.14, 0.14), Vector3(rig_x, 1.5, 0.9), _mat(Color("#8a8a92"), 0.6), false)
	for bx in range(-5, 6):
		_cyl_p(self, 0.05, 0.05, 0.5, Vector3(rig_x + float(bx), 1.22, 0.9), _mat(Color("#c9c2b2"), 0.6), Vector3.ZERO, false, 6)
		_halo_fx(Vector3(rig_x + float(bx), 0.95, 0.9), Vector2(1.1, 1.4), Color("#d8ecf4"), 0.12, "pulse", 1.4, float(bx))
	# wheels
	for wl in [-1.5, 1.5]:
		_cyl_p(self, 0.62, 0.62, 0.34, Vector3(rig_x + wl, 0.62, -1.0), _mat(Color("#2a2a2e"), 0.9), Vector3(0, 0, PI * 0.5), true, 16)
	# a driver seat + steering wheel silhouette
	_box(Vector3(0.7, 0.7, 0.6), Vector3(rig_x, 2.9, 0.2), _mat(Color("#3a3a2e"), 0.9), true)
	_cyl_p(self, 0.28, 0.28, 0.06, Vector3(rig_x, 3.4, 0.5), _mat(Color("#1e1e22"), 0.8), Vector3(1.2, 0, 0), false, 14)
	# dawn light from behind + wet ground sheen
	_omni(Vector3(zx - 6.0, 5.5, -12.0), Color("#ffb070"), 1.8, 30.0, 1.0)
	_omni(Vector3(zx + 4.0, 6.0, 2.0), Color("#cfe4f0"), 1.0, 20.0, 1.2)
	_floor_glow(Vector3(zx, 0, 1.0), Vector2(24.0, 14.0), Color(1.0, 0.72, 0.46, 0.14))

# ---------------------------------------------------------------- zone 420: village store / packing line (the ending)
func _build_zone_420() -> void:
	var zx := 420.0
	var PZ := -4.38
	_tile_floor(zx, Color("#c9c0a2"), Color("#8a8064"), Color("#b0a686"), 9, 9, 0.45, 0.55)
	_wall_shell(zx, Color("#d8cfb0"), Color("#9a8a6a"), Color("#5a4a36"))
	# storefront sign
	_panel(zx, 5.45, 5.4, 0.9, Color("#4a3a2a"), Color("#c9a24a"))
	_label("SATTEL & SÄCKEL", Vector3(zx, 5.56, PZ), Color(1.06, 0.94, 0.72), 44, 0.0040, 5, Color("#1a1208"))
	_label("LANDHANDEL · SEIT 1912", Vector3(zx, 5.20, PZ), Color(0.84, 0.76, 0.58), 17, 0.0031)
	# shelves of goods + sacks
	for sy in [4.2, 3.1, 2.0]:
		_box(Vector3(6.6, 0.08, 0.5), Vector3(zx - 3.6, sy, -4.1), _mat(Color("#8a6a44"), 0.85), true)
		for i in range(7):
			var gx := zx - 6.4 + float(i) * 0.9
			_box(Vector3(0.42, 0.34, 0.34), Vector3(gx, sy + 0.22, -4.05), _mat(Color(["#c9a24a", "#8a5a34", "#5f7a4a", "#b8403a"][i % 4]), 0.8), false)
			_box(Vector3(0.30, 0.10, 0.02), Vector3(gx, sy + 0.26, -3.87), _mat(Color("#f2ecdc"), 0.9), false)
	# sacks stacked (grain)
	for s in [[3.4, 0.55, 0.0], [4.5, 0.55, 0.2], [3.9, 1.5, 0.1], [5.4, 0.5, -0.3]]:
		_box(Vector3(0.95, 0.9, 0.8), Vector3(zx + float(s[0]), float(s[1]), -3.6 + float(s[2])), _mat(Color("#c9b48a"), 0.95), true)
		_box(Vector3(0.4, 0.04, 0.02), Vector3(zx + float(s[0]), float(s[1]) + 0.2, -3.18 + float(s[2])), _mat(Color("#7a5a34"), 0.9), false)
	# counter where the farmer buys
	_counter(zx - 1.0, -2.6, 5.4, 1.3, 1.25, Color("#7a5a3c"), Color("#c9b48a"))
	_cyl_p(self, 0.20, 0.24, 0.5, Vector3(zx - 2.4, 1.50, -2.5), _mat(Color("#c9a24a"), 0.5, Color(0, 0, 0), 0.0, 0.4), Vector3.ZERO, true, 16)
	# warm ceiling lamps
	_pendant(zx - 3.4, 5.9, -1.8, Color("#ffd8a0"), 0.24, 0.95)
	_pendant(zx + 2.6, 5.9, -1.9, Color("#ffd8a0"), 0.24, 0.95)
	_omni(Vector3(zx - 0.5, 5.2, -1.6), Color("#ffdcae"), 1.3, 14.0, 1.2)
	# window with the yellow flowers showing outside (the last shot callback)
	_panel(zx + 5.6, 3.9, 1.9, 2.1, Color("#0d1b2a"), Color("#6a5236"), -4.56, 0.07)
	_box(Vector3(1.66, 1.86, 0.05), Vector3(zx + 5.6, 3.9, -4.47), _mat(Color("#cfe4b0"), 0.2, Color("#d8f0b0"), 0.6), false)
	_ragwort(zx + 5.5, 3.2, -4.45, 0.55)
	_ragwort(zx + 5.9, 3.3, -4.45, 0.45)
	_floor_glow(Vector3(zx, 0, -1.6), Vector2(12.0, 7.0), Color(1.0, 0.80, 0.52, 0.20))
	_floor_glow(Vector3(zx + 5.4, 0, -3.4), Vector2(2.6, 3.0), Color(0.80, 0.94, 0.50, 0.16))
