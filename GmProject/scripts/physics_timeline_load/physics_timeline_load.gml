function physics_timeline_load(map)
{
	// Legacy projects keep their original default values, independent of user preferences.
	physics_timeline_init(false)
	var data = map[?"physics"];
	if (!ds_map_valid(data))
		return 0
	var names = [ "mode", "shape", "mass", "bounce", "friction", "damping", "velocity_x", "velocity_y", "velocity_z", "gravity_scale", "frames", "launch_frame", "joint_stiffness", "joint_damping", "collide_connected", "wind_x", "wind_y", "wind_z" ];
	for (var i = 0; i < array_length(names); i++)
		physics_settings[i] = physics_setting_clamp(i, value_get_real(data[?names[i]], physics_settings[i]))
	physics_link = value_get_string(data[?"link"], "")
}


