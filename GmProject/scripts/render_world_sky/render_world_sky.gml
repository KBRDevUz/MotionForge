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
	
	// Daylight rainbow in light rain, opposite the sun. This is a scene
	// phenomenon, not a permanent sky object; it is absent in heavy cloud/storm.
	if (render_mode = e_render_mode.COLOR && !env_background_image_show)
		weather_render_rainbow(dis)

	// Clear shader
	with (render_shader_obj)
		shader_clear()
	gpu_set_zwriteenable(true)
	
	render_alpha_hash = hashprev
	render_set_uniform_int(e_uniform.ALPHA_HASH, render_alpha_hash)
}


/// @desc Lightweight atmospheric rainbow facing away from the current sun.
function weather_render_rainbow(dis)
{
	if (!render_weather_enabled || !weather_rain_mode(env_weather) ||
		env_weather = "storm" || env_weather = "downpour" ||
		env_weather_intensity <= 0 || env_weather_intensity > 0.65)
		return 0

	// The sun direction points down during daytime in this renderer.
	var sunxy, sunheight;
	sunxy = point_distance(0, 0, env_sun_direction[X], env_sun_direction[Y])
	sunheight = -env_sun_direction[Z]
	if (sunxy < 0.15 || sunheight < 0.08 || sunheight > 0.85)
		return 0

	var radius, forwardx, forwardy, rightx, righty, centerx, centery, basez, alpha;
	radius = dis * 0.19
	forwardx = -env_sun_direction[X] / sunxy
	forwardy = -env_sun_direction[Y] / sunxy
	rightx = -forwardy
	righty = forwardx
	centerx = cam_from[X] + forwardx * dis * 0.60
	centery = cam_from[Y] + forwardy * dis * 0.60
	basez = cam_from[Z] - radius * 0.18
	alpha = (1 - weather_cloud_amount(env_weather, env_weather_intensity)) * 0.38 * env_weather_intensity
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
		var outer, inner;
		outer = radius * (1 + (7 - band) * 0.012)
		inner = outer - radius * 0.012
		vbuffer_start()
		for (var segment = 0; segment < 32; segment++)
		{
			var a0, a1, u0, u1, z0, z1, x0, y0, x1, y1, ix0, iy0, ix1, iy1, iz0, iz1;
			a0 = segment * pi / 32
			a1 = (segment + 1) * pi / 32
			u0 = cos(a0)
			u1 = cos(a1)
			x0 = centerx + rightx * outer * u0
			y0 = centery + righty * outer * u0
			x1 = centerx + rightx * outer * u1
			y1 = centery + righty * outer * u1
			ix0 = centerx + rightx * inner * u0
			iy0 = centery + righty * inner * u0
			ix1 = centerx + rightx * inner * u1
			iy1 = centery + righty * inner * u1
			z0 = basez + outer * sin(a0)
			z1 = basez + outer * sin(a1)
			iz0 = basez + inner * sin(a0)
			iz1 = basez + inner * sin(a1)
			vbuffer_add_triangle_real(x0,y0,z0, ix0,iy0,iz0, x1,y1,z1, 0,0, 0,1, 1,0)
			vbuffer_add_triangle_real(ix0,iy0,iz0, ix1,iy1,iz1, x1,y1,z1, 0,1, 1,1, 1,0)
		}
		var rainbow_buffer = vbuffer_done()
		render_set_uniform_color(e_uniform.BLEND_COLOR, spectrum[band], alpha)
		vbuffer_render(rainbow_buffer)
		vbuffer_destroy(rainbow_buffer)
	}
	render_set_uniform_color(e_uniform.BLEND_COLOR, c_white, 1)
}
