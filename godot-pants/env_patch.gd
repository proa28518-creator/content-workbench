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

