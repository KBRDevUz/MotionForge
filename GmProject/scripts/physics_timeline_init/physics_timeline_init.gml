/// @desc Initialize opt-in physics settings on a timeline
function physics_timeline_init(usepreference = true)
{
	// Mode, shape, mass, bounce, friction, damping, velocity XYZ, gravity scale, bake frames, launch frame
	physics_settings = [ 0, 5, 1, 0.3, 0.5, 0.05, 0, 0, 0, 1, 120, 0, 1, 1, 0, 0, 0, 0 ]
	if (usepreference)
		physics_settings[10] = clamp(round(value_get_real(app.setting_physics_bake_frames, 120)), 1, 900)
	physics_link = ""
	physics_link_missing = false
}


