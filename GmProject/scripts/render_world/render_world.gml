function render_world(mode)
{
	// Choose shader
	render_mode = mode

	render_depth_pass = (
		mode = e_render_mode.DEPTH ||
		mode = e_render_mode.HIGH_LIGHT_SUN_DEPTH ||
		mode = e_render_mode.HIGH_LIGHT_SPOT_DEPTH ||
		mode = e_render_mode.HIGH_LIGHT_POINT_DEPTH
	)
	
	// Scene tests need full color and fog setup for the premultiplied lighting mask
	render_fast_pass = (
		render_depth_pass ||
		mode = e_render_mode.CLICK ||
		mode = e_render_mode.SELECT ||
		mode = e_render_mode.PLACE_SELECT ||
		mode = e_render_mode.PLACE_PARENT
	)

	// Select shader object
	if (mode = e_render_mode.COLOR && render_color_combined)
		render_shader_obj = shader_map[?shader_high_gbuffers_color]
	else if (mode = e_render_mode.G_BUFFERS && render_sun_combined)
		render_shader_obj = shader_map[?shader_high_gbuffers_sun]
	else if (mode = e_render_mode.AUXILIARY && !render_auxiliary_material)
		render_shader_obj = shader_map[?shader_high_auxiliary_standard]
	else
		render_shader_obj = shader_map[?render_mode_shader_map[?mode]]

	with (render_shader_obj)
		shader_use()
	
	if (mode = e_render_mode.AUXILIARY && !render_auxiliary_material)
		render_set_uniform_int(e_uniform.GLOW_PASS, render_glow)
	
	shader_check_uniform = true
	render_world_blocks_transparent = (render_depth_pass ? null : false)
	
	render_world_tl_reset()
	
	// Record only scene color submissions for raycasting, including the transparent block list
	var colorpass = (mode = e_render_mode.COLOR || mode = e_render_mode.COLOR_FOG || mode = e_render_mode.COLOR_FOG_LIGHTS);
	var weatherpass = (render_weather_enabled && render_particles && (weather_has_precipitation(app.env_weather) || (app.env_weather_roof_snow && weather_ground_snow() > 0)) &&
		(colorpass || mode = e_render_mode.G_BUFFERS || mode = e_render_mode.AUXILIARY || mode = e_render_mode.DEPTH || mode = e_render_mode.SCENE_TEST));
	if (((render_world_bounds_owner = app.view_main || render_world_bounds_owner = app.view_second) && colorpass) ||
		(weatherpass && render_weather_key = ""))
		world_raycast_begin(render_world_bounds_owner)

	// Placed parent
	if (mode = e_render_mode.PLACE_PARENT)
		render_world_list(render_place_parent_list)
	
	// Order-independent render
	else if (render_fast_pass)
	{
		render_world_environment()
		render_world_list(app.project_timeline_list)
	}
	else
	{
		// Negative depth objects
		render_world_list(render_depth_list_current[e_depth_list.NEGATIVE])
		
		// Ground and clouds
		render_world_environment()
		
		// Default opaque objects and neutral depth
		render_world_list(render_list_default)
		
		// Positive depth objects
		render_world_list(render_depth_list_current[e_depth_list.POSITIVE])
	}
	
	world_raycast_end()

	// Prevent the last mesh's snow uniform from leaking into precipitation or overlays.
	render_set_uniform(e_uniform.WEATHER_SNOW, 0)
	if (weatherpass)
	{
		weather_render_prepare()
		weather_render_precipitation()
	}

	render_world_blocks_transparent = null

	render_world_tl_reset()
	
	with (render_shader_obj)
		shader_clear()
	
	if (gpu_get_tex_filter())
		gpu_set_tex_filter(false)
	
	shader_check_uniform = false
	render_fast_pass = false
	render_depth_pass = false
	render_world_count++
}
