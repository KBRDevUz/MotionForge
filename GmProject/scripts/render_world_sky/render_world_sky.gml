/// @desc Draws the sky or custom background as either a skybox or skysphere.

function render_world_sky()
{
	if (!render_background)
		return 0
	
	var hashprev = render_alpha_hash;
	render_alpha_hash = false
	render_set_uniform_int(e_uniform.ALPHA_HASH, render_alpha_hash)
	
	// Choose shader
	render_shader_obj = shader_map[?shader_blend]
	with (render_shader_obj)
		shader_use()
	
	var dis = project_render_distance * 0.75;
	gpu_set_zwriteenable(false)
	
	// Image
	if (env_background_image_show && env_background_image != null && env_background_image_type != "image")
	{
		var vbuf;
		
		if (env_background_image_type = "sphere") // Sphere
		{
			if (!env_background_image_sphere_vbuffer)
				env_background_image_sphere_vbuffer = vbuffer_create_sphere(1, point2D(1, 0), point2D(0, 1), 32, true, true)
			 vbuf = env_background_image_sphere_vbuffer
		}
		else if (env_background_image_type = "box") // Box
		{
			if (env_background_image_box_mapped)
			{
				if (!env_background_image_cube_mapped_vbuffer)
					env_background_image_cube_mapped_vbuffer = vbuffer_create_cube(0.75, point2D(0, 0), point2D(1, 1), -1, 1, true, true)
				vbuf = env_background_image_cube_mapped_vbuffer
			}
			else
			{
				if (!env_background_image_cube_vbuffer)
					env_background_image_cube_vbuffer = vbuffer_create_cube(0.75, point2D(1, 0), point2D(0, 1), 1, 1, true, false)
				vbuf = env_background_image_cube_vbuffer
			}
		}
		
		render_set_uniform_color(e_uniform.BLEND_COLOR, c_white, 1)
		render_set_texture(env_background_image, env_background_image.texture)
		vbuffer_render(vbuf, cam_from, point3D(0, 0, env_background_image_rotation), vec3(dis))
	}
	
	// Fog
	if (env_fog_show && env_fog_sky)
	{
		if (env_fog_vbuffer = null)
			env_fog_vbuffer = vbuffer_create_sphere(1, point2D(0, 0), point2D(1, 1), 16, true, true)
		
		gpu_set_texrepeat(false)
		
		shader_texture_filter_linear = false
		render_set_uniform_color(e_uniform.BLEND_COLOR, env_fog_color_final, 1)
		render_set_texture(null, spr_fog)
		
		// Fog sphere radius cannot exceed render distance
		var fogscalemath, fogscalexy, fogscalez;
		fogscalemath = ((env_fog_height / 1000) + ((env_fog_height / 1000) * max(env_sunrise_alpha, env_sunset_alpha)))
		fogscalexy = fogscalemath < 1 ? dis : dis / fogscalemath
		fogscalez = fogscalemath > 1 ? dis : dis * fogscalemath
		vbuffer_render(env_fog_vbuffer, cam_from, vec3(0), vec3(fogscalexy, fogscalexy, fogscalez))
		
		//shader_texture_filter_linear = false
		
		gpu_set_texrepeat(true)
	}
	
	// Sky
	if (!env_background_image_show)
	{
		var skymat = matrix_build(cam_from[X], cam_from[Y], cam_from[Z], env_sky_time, 0, env_sky_rotation, 1, 1, 1);
		
		gpu_set_blendmode(bm_add)
		
		// Stars
		if (env_night_alpha > 0)
		{
			if (env_sky_stars_vbuffer = null)
				env_sky_stars_vbuffer = vbuffer_create_cube(0.75, point2D(0, 0), point2D(2, 2), false, false, true, false)
			
			render_set_uniform_color(e_uniform.BLEND_COLOR, env_night_sky_stars_color, env_night_alpha)
			render_set_texture(null, spr_stars)
			vbuffer_render_matrix(env_sky_stars_vbuffer, matrix_multiply(matrix_build(0, 0, 0, 0, 0, 0, dis, dis, dis), skymat))
		}
		
		// Sun
		var vis = percent(vec3_dot(env_sun_direction, vec3(0, 0, 1)), -0.15, 0);
		
		if (env_sky_sun_moon_vbuffer = null)
			env_sky_sun_moon_vbuffer = vbuffer_create_surface(1, point2D(0, 0), point2D(1, 1), false)
		
		render_set_uniform_color(e_uniform.BLEND_COLOR, c_white, vis)
		
		var sunres = res_eval(env_sky_sun_tex);
		render_apply_res(sunres)
		
		if (sunres.type = e_res_type.PACK)
			render_set_texture(sunres, sunres.sun_texture)
		else
			render_set_texture(sunres, sunres.texture)
			
		var sca = (dis / 15000) * 1850;
		vbuffer_render_matrix(env_sky_sun_moon_vbuffer, matrix_multiply(matrix_build(0, 0, min(dis * 0.7, max(0, (dis * 0.7) / env_sky_sun_scale)), 90, 0, 0 + env_sky_sun_angle, sca * min(1, env_sky_sun_scale), sca * min(1, env_sky_sun_scale), sca), skymat))
		
		// Moon
		vis = percent(vec3_dot(env_sun_direction, vec3(0, 0, -1)), -0.15, 0)
		
		render_set_uniform_color(e_uniform.BLEND_COLOR, c_white, vis)
		
		var moonres = res_eval(env_sky_moon_tex);
		render_apply_res(moonres)
		
		if (moonres.type = e_res_type.PACK && moonres.ready)
		{
			var phase = env_sky_moon_phase;
			render_set_texture(moonres, moonres.moon_textures[phase])
		}
		else
			render_set_texture(moonres, moonres.texture)
			
		vbuffer_render_matrix(env_sky_sun_moon_vbuffer, matrix_multiply(matrix_build(0, 0, max(-dis * 0.7, min(0, (-dis * 0.7) / env_sky_moon_scale)), -90, 0, 0 - env_sky_moon_angle, sca * min(1, env_sky_moon_scale), sca * min(1, env_sky_moon_scale), sca), skymat))
		
		gpu_set_blendmode(bm_normal)
	}
	
	// Daylight rainbow in light rain or residual moisture, opposite the sun.
	if (render_mode = e_render_mode.COLOR && !env_background_image_show)
		weather_render_rainbow(dis)

	// Clear shader
	with (render_shader_obj)
		shader_clear()
	gpu_set_zwriteenable(true)
	
	render_alpha_hash = hashprev
	render_set_uniform_int(e_uniform.ALPHA_HASH, render_alpha_hash)
}


/// @desc Primary rainbow on the approximately 40–42 degree anti-solar cone.
function weather_rainbow_vertex(distance, axis, right, up, theta, phi)
{
	var radial = sin(theta);
	var axial = cos(theta);
	var side = radial * cos(phi);
	var rise = radial * sin(phi);
	return [cam_from[X] + distance * (axis[X] * axial + right[X] * side + up[X] * rise),
		cam_from[Y] + distance * (axis[Y] * axial + right[Y] * side + up[Y] * rise),
		cam_from[Z] + distance * (axis[Z] * axial + right[Z] * side + up[Z] * rise)]
}

function weather_render_rainbow(dis)
{
	if (!render_weather_enabled || !render_background)
		return 0

	var sunxy = point_distance(0, 0, env_sun_direction[X], env_sun_direction[Y]);
	var sunheight = env_sun_direction[Z];
	var alpha = weather_rainbow_strength(env_weather, env_weather_intensity, weather_ground_wetness(), weather_ground_ice(), sunheight);
	if (sunxy < 0.001 || alpha <= 0.001)
		return 0

	var axis = [-env_sun_direction[X], -env_sun_direction[Y], -sunheight];
	var right = [-axis[Y] / sunxy, axis[X] / sunxy, 0];
	var up = [axis[X] * sunheight / sunxy, axis[Y] * sunheight / sunxy, sunxy];
	var spectrum = [
		make_color_rgb(255, 65, 65),
		make_color_rgb(255, 153, 58),
		make_color_rgb(255, 233, 80),
		make_color_rgb(105, 221, 100),
		make_color_rgb(82, 176, 245),
		make_color_rgb(113, 112, 221),
		make_color_rgb(180, 112, 220)
	]
	render_set_texture(null, 0)
	for (var band = 0; band < array_length(spectrum); band++)
	{
		var outer = degtorad(42 - band * 2 / 7);
		var inner = degtorad(42 - (band + 1) * 2 / 7);
		// Clip the inner cone strictly against the horizon. The ring above
		// it is a continuous arc, never a ground-level floating plane.
		var cutoff = arcsin(clamp(sunheight * cos(inner) / (sunxy * sin(inner)), 0, 1));
		var span = pi - 2 * cutoff;
		if (span <= 0.001)
			continue
		vbuffer_start()
		for (var segment = 0; segment < 32; segment++)
		{
			var a0 = cutoff + segment * span / 32;
			var a1 = cutoff + (segment + 1) * span / 32;
			var p0 = weather_rainbow_vertex(dis * 0.95, axis, right, up, outer, a0);
			var p1 = weather_rainbow_vertex(dis * 0.95, axis, right, up, outer, a1);
			var q0 = weather_rainbow_vertex(dis * 0.95, axis, right, up, inner, a0);
			var q1 = weather_rainbow_vertex(dis * 0.95, axis, right, up, inner, a1);
			vbuffer_add_triangle_real(p0[X],p0[Y],p0[Z], q0[X],q0[Y],q0[Z], p1[X],p1[Y],p1[Z], 0,0, 0,1, 1,0)
			vbuffer_add_triangle_real(q0[X],q0[Y],q0[Z], q1[X],q1[Y],q1[Z], p1[X],p1[Y],p1[Z], 0,1, 1,1, 1,0)
		}
		var rainbowbuffer = vbuffer_done()
		render_set_uniform_color(e_uniform.BLEND_COLOR, spectrum[band], alpha)
		vbuffer_render(rainbowbuffer)
		vbuffer_destroy(rainbowbuffer)
	}
	render_set_uniform_color(e_uniform.BLEND_COLOR, c_white, 1)
}
