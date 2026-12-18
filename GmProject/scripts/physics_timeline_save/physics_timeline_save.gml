function physics_timeline_save()
{
	var defaults, changed, names;
	defaults = [ 0, 5, 1, 0.3, 0.5, 0.05, 0, 0, 0, 1, 120, 0, 1, 1, 0, 0, 0, 0 ]
	changed = physics_link != ""
	for (var i = 0; i < array_length(defaults); i++)
		changed = changed || physics_settings[i] != defaults[i]
	if (!changed)
		return 0

	names = [ "mode", "shape", "mass", "bounce", "friction", "damping", "velocity_x", "velocity_y", "velocity_z", "gravity_scale", "frames", "launch_frame", "joint_stiffness", "joint_damping", "collide_connected", "wind_x", "wind_y", "wind_z" ]
	json_save_object_start("physics")
	for (var i = 0; i < array_length(names); i++)
		json_save_var(names[i], physics_settings[i])
	json_save_var("link", json_string_encode(physics_link))
	json_save_object_done()
}


