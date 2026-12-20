/// @desc Sets the shader and defines the common uniforms.

function shader_use()
{
	shader_set(shader)
	
	shader_texture_binding = null
	
	// Default color
	shader_blend_color = c_white
	shader_blend_alpha = 1
	render_set_uniform_color(e_uniform.BLEND_COLOR, c_white, 1)
	render_set_uniform(e_uniform.WEATHER_SNOW, 0)
	
	render_set_uniform(e_uniform.METALLIC, 0)
	render_set_uniform(e_uniform.ROUGHNESS, 1)
	render_set_uniform(e_uniform.NORMAL_STRENGTH, 1)
	
	render_set_uniform(e_uniform.AA_MATRIX, aa_matrix)
	render_set_uniform(e_uniform.TAA_MATRIX, aa_matrix)
	
	render_set_uniform(e_uniform.SAMPLE_INDEX, render_sample_current)
	render_set_uniform_int(e_uniform.ALPHA_HASH, render_alpha_hash)
	
	render_set_uniform_int(e_uniform.HAS_NORMAL_MAP, 0)
	
	render_set_uniform(e_uniform.GAMMA, render_gamma)
	
	// Set wind
	if (!is_undefined(uniform_handle[e_uniform.TIME]) && uniform_handle[e_uniform.TIME] > -1)
	{
		// The same deterministic gust clock animates precipitation and
		// wind-sensitive mesh vertices (foliage, flags and tagged models).
		var windgust = 1;
		if (render_weather_enabled && render_background && app.env_wind && app.setting_wind_enable)
			windgust += clamp((weather_wind_strength(weather_seconds(),
				weather_number(app.env_wind_directional_speed, 0.2, 0, 10),
				weather_number(app.env_weather_gust, 0, 0, 3), app.env_weather_seed) - 1) * 0.25, 0, 0.75)
		render_set_uniform(e_uniform.TIME, app.env_time)
		render_set_uniform(e_uniform.WIND_ENABLE, 0)
		render_set_uniform(e_uniform.WIND_TERRAIN, 1)
		render_set_uniform(e_uniform.WIND_SPEED, app.env_wind * app.env_wind_speed)
		render_set_uniform(e_uniform.WIND_STRENGTH, app.env_wind_strength * app.setting_wind_enable * windgust)

		// Match rain, snow and clouds: a 0-degree wind moves along +X.
		render_set_uniform_vec2(e_uniform.WIND_DIRECTION, lengthdir_x(1, app.env_wind_direction), lengthdir_y(1, app.env_wind_direction))
		render_set_uniform(e_uniform.WIND_DIRECTIONAL_SPEED, app.env_wind * app.env_wind_directional_speed * .1 * app.env_time)
		render_set_uniform(e_uniform.WIND_DIRECTIONAL_STRENGTH, app.env_wind * app.env_wind_directional_strength * app.setting_wind_enable * windgust)
	}

	if (!is_undefined(uniform_handle[e_uniform.WATER_MATERIAL_TIME]) && uniform_handle[e_uniform.WATER_MATERIAL_TIME] > -1)
	{
		render_set_uniform(e_uniform.WATER_MATERIAL_TIME, app.env_time * app.project_render_water_wave_speed)
		render_set_uniform(e_uniform.WATER_MATERIAL_STRENGTH, app.project_render_water_wave_strength)
		render_set_uniform(e_uniform.WATER_MATERIAL_SCALE, app.project_render_water_wave_scale)
		render_set_uniform_int(e_uniform.WATER_MATERIAL_OCTAVES, app.project_render_water_wave_detail)
	}
	
	// Set fog
	if (!is_undefined(uniform_handle[e_uniform.FOG_SHOW]) && uniform_handle[e_uniform.FOG_SHOW] > -1)
	{
		var fogdensity, foghaze, fogdistance, fogsize, fogheight, windpower;
		fogdensity = (render_mode = e_render_mode.COLOR || render_mode = e_render_mode.SCENE_TEST || render_mode = e_render_mode.AUXILIARY || render_mode = e_render_mode.HIGH_FOG) ? 0.5 : 1
		if (app.env_fog_physical) fogdensity = 1;
		foghaze = 0
		if (render_weather_enabled && render_background && app.env_fog_show)
		{
			windpower = (app.env_wind && app.setting_wind_enable) ? app.env_wind_directional_strength : 0
			foghaze = weather_fog_haze(app.env_weather, app.env_weather_intensity, app.env_weather_climate[1],
				windpower, weather_seconds(), app.env_weather_seed)
		}
		// Fog always uses the authored distance, size and height as its baseline.
		// The profile only changes GPU uniforms, never saved Environment properties.
		fogdistance = max(1, app.env_fog_distance * (1 - 0.38 * foghaze))
		fogsize = max(1, app.env_fog_size * (1 - 0.25 * foghaze))
		fogheight = app.env_fog_height + block_size * 3 * foghaze
		render_set_uniform_int(e_uniform.FOG_SHOW, fog_shader_mode(app.env_fog_show))
		render_set_uniform_int(e_uniform.FOG_PASS, render_mode = e_render_mode.COLOR && (render_fog_combined || !render_auxiliary))
		render_set_uniform(e_uniform.FOG_DENSITY, fogdensity * (1 + 1.4 * foghaze))
		render_set_uniform_color(e_uniform.FOG_COLOR, app.env_fog_object_color_final, 1)
		render_set_uniform(e_uniform.FOG_DISTANCE, fogdistance)
		render_set_uniform(e_uniform.FOG_SIZE, fogsize)
		render_set_uniform(e_uniform.FOG_HEIGHT, fogheight)
	}
	
	// Set camera position
	if (!is_undefined(uniform_handle[e_uniform.CAMERA_POSITION]) && uniform_handle[e_uniform.CAMERA_POSITION] > -1)
		render_set_uniform_vec3(e_uniform.CAMERA_POSITION, cam_from[X], cam_from[Y], cam_from[Z])
	
	// Block emissive
	if (!is_undefined(uniform_handle[e_uniform.DEFAULT_EMISSIVE]) && uniform_handle[e_uniform.DEFAULT_EMISSIVE] > -1)
		render_set_uniform(e_uniform.DEFAULT_EMISSIVE, app.project_render_block_emissive)
	
	// Block subsurface scattering
	if (!is_undefined(uniform_handle[e_uniform.DEFAULT_SUBSURFACE]) && uniform_handle[e_uniform.DEFAULT_SUBSURFACE] > -1)
		render_set_uniform(e_uniform.DEFAULT_SUBSURFACE, app.project_render_block_subsurface)
	
	// Subsurface backlight
	if (!is_undefined(uniform_handle[e_uniform.SSS_BACKLIGHT_SPREAD]) && uniform_handle[e_uniform.SSS_BACKLIGHT_SPREAD] > -1)
		render_set_uniform(e_uniform.SSS_BACKLIGHT_SPREAD, 1 - app.project_render_subsurface_backlight_spread)
	
	if (!is_undefined(uniform_handle[e_uniform.SSS_BACKLIGHT_STRENGTH]) && uniform_handle[e_uniform.SSS_BACKLIGHT_STRENGTH] > -1)
		render_set_uniform(e_uniform.SSS_BACKLIGHT_STRENGTH, app.project_render_subsurface_backlight_strength)

	if (!is_undefined(uniform_handle[e_uniform.SSS_BRIGHT_BACKLIGHT]) && uniform_handle[e_uniform.SSS_BRIGHT_BACKLIGHT] > -1)
		render_set_uniform_int(e_uniform.SSS_BRIGHT_BACKLIGHT, app.project_render_subsurface_bright_backlight)
	
	// Glint
	render_set_uniform_int(e_uniform.GLINT_PASS, render_glint)
	
	if (!is_undefined(uniform_handle[e_uniform.GLINT_ENABLED]) && uniform_handle[e_uniform.GLINT_ENABLED] > -1 &&
		(render_mode != e_render_mode.G_BUFFERS || render_glint))
	{
		var res = res_eval(project_pack_res);
		if (res.glint_armor_texture = null)
			res = mc_res
		
		var tex = res.glint_armor_texture;
		texture_set_stage(sampler_handle[e_sampler.GLINT_TEXTURE], sprite_get_texture(tex, 0))
		gpu_set_texrepeat_ext(sampler_handle[e_sampler.GLINT_TEXTURE], true)
		gpu_set_tex_filter_ext(sampler_handle[e_sampler.GLINT_TEXTURE], true)
		
		render_set_uniform_vec2(e_uniform.GLINT_SIZE, sprite_get_width(tex)*2, sprite_get_height(tex)*2)
		render_set_uniform_vec2(e_uniform.GLINT_OFFSET, app.env_time * (0.000625) * app.project_render_glint_speed, app.env_time * (0.00125) * app.project_render_glint_speed)
		render_set_uniform_int(e_uniform.GLINT_ENABLED, 1)
		render_set_uniform(e_uniform.GLINT_STRENGTH, app.project_render_glint_strength)
	}
	
	// Texture drawing
	render_set_uniform(e_uniform.MASK, bool_to_float(shader_mask))
	
	if (!is_undefined(uniform_handle[e_uniform.TEXTURE_OFFSET]) && uniform_handle[e_uniform.TEXTURE_OFFSET] > -1)
		render_set_uniform_vec2(e_uniform.TEXTURE_OFFSET, 0, 0)
	
	// Tone mapping in quick mode
	if (renderer_current = e_renderer.QUICK && render_mode = e_render_mode.COLOR_FOG)
		shader_tonemap_set()

	// Init script
	if (script > -1)
		script_execute(script)
}

// 0 disabled, 1 legacy transition, 2 height-dependent Beer–Lambert extinction.
function fog_shader_mode(enabled)
{
    return enabled ? (app.env_fog_physical ? 2 : 1) : 0
}
