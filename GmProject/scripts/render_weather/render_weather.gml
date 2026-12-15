/// @desc Draw bounded, deterministic world-space rain and snow geometry.
// Cached vertex buffer is reused across color, depth, light and sample passes.

function render_weather()
{
	// Keep scene geometry consistent in combined, individual and all-pass outputs
	if (!render_weather_enabled || !render_background ||
		(env_weather != "rain" && env_weather != "snow"))
		return 0

	// Never register weather in picking/raycasting or shadow depth caches
	if (render_mode = e_render_mode.CLICK || render_mode = e_render_mode.SELECT ||
		render_mode = e_render_mode.PLACE_SELECT || render_mode = e_render_mode.PLACE_PARENT ||
		render_mode = e_render_mode.HIGH_LIGHT_SUN_DEPTH || render_mode = e_render_mode.HIGH_LIGHT_POINT_DEPTH ||
		render_mode = e_render_mode.HIGH_LIGHT_SPOT_DEPTH)
		return 0

	var rain, cell, cx, cy, cz, seconds, windx, windy, speed, count, key;
	rain = (env_weather = "rain")
	cell = block_size * 4
	cx = floor(cam_from[X] / cell)
	cy = floor(cam_from[Y] / cell)
	cz = floor(cam_from[Z] / cell)
	seconds = timeline_marker / max(1, project_tempo)
	speed = block_size * (rain ? 18 : 2.2)
	windx = env_wind ? lengthdir_x(block_size * env_wind_directional_strength, env_wind_direction) : 0
	windy = env_wind ? lengthdir_y(block_size * env_wind_directional_strength, env_wind_direction) : 0
	count = 4 + 4 * env_weather_density
	key = env_weather + "|" + string(env_weather_density) + "|" + string(cx) + "|" + string(cy) + "|" + string(cz) +
		"|" + string(timeline_marker) + "|" + string(project_tempo) + "|" + string(windx) + "|" + string(windy) + "|" + string(env_ground_show)

	submit_batch()
	if (render_weather_vbuffer = null || render_weather_key != key)
	{
		if (render_weather_vbuffer != null)
			vbuffer_destroy(render_weather_vbuffer)
		vbuffer_start()

		// 5 x 5 x 3 cells, at most 900 drops/flakes; no per-particle instances
		for (var gx = cx - 2; gx <= cx + 2; gx++)
		for (var gy = cy - 2; gy <= cy + 2; gy++)
		for (var gz = cz - 1; gz <= cz + 1; gz++)
		for (var i = 0; i < count; i++)
		{
			var seed, xx, yy, zz, px, py, pz, wid, len, dxw, dyw;
			seed = gx * 127.1 + gy * 311.7 + gz * 74.7 + i * 19.19
			px = sin(seed) * 43758.5453 + seconds * windx / cell
			py = sin(seed + 79.7) * 24634.6345 + seconds * windy / cell
			pz = sin(seed + 151.3) * 18731.5342 - seconds * speed / cell
			if (!rain)
			{
				px += sin(seconds * 1.4 + seed) * 0.025
				py += cos(seconds * 1.1 + seed) * 0.025
			}
			xx = (gx + px - floor(px)) * cell
			yy = (gy + py - floor(py)) * cell
			zz = (gz + pz - floor(pz)) * cell
			// Built-in infinite ground plane only; no per-block collision simulation
			if (env_ground_show && zz <= 0)
				continue

			wid = block_size * (rain ? 0.012 : 0.034)
			len = block_size * (rain ? 0.38 : 0.065)
			dxw = rain ? windx * len / max(1, speed) : 0
			dyw = rain ? windy * len / max(1, speed) : 0
			// Crossed quads are visible from all camera orientations
			vbuffer_add_triangle_real(xx-wid, yy, zz, xx+wid, yy, zz, xx+wid-dxw, yy-dyw, zz+len, 0,0, 1,0, 1,1)
			vbuffer_add_triangle_real(xx-wid, yy, zz, xx+wid-dxw, yy-dyw, zz+len, xx-wid-dxw, yy-dyw, zz+len, 0,0, 1,1, 0,1)
			vbuffer_add_triangle_real(xx, yy-wid, zz, xx, yy+wid, zz, xx-dxw, yy+wid-dyw, zz+len, 0,0, 1,0, 1,1)
			vbuffer_add_triangle_real(xx, yy-wid, zz, xx-dxw, yy+wid-dyw, zz+len, xx-dxw, yy-wid-dyw, zz+len, 0,0, 1,1, 0,1)
		}
		render_weather_vbuffer = vbuffer_done()
		render_weather_key = key
	}

	// Reset timeline state and bind the engine's untextured material
	render_world_tl_reset()
	render_set_culling(false)
	shader_texture_surface = false
	render_set_texture(null, 0)
	render_set_uniform_int(e_uniform.IS_GROUND, 0)
	render_set_uniform_int(e_uniform.IS_SKY, 0)
	render_set_uniform_color(e_uniform.BLEND_COLOR, rain ? make_color_rgb(178, 202, 224) : c_white, 1)
	if (!render_fast_pass)
	{
		render_set_material_textures_none()
		render_set_uniform(e_uniform.ROUGHNESS, 1)
		render_set_uniform(e_uniform.SSAO, 0)
		// Timeline reset clears glow caches but leaves the auxiliary shader uniforms
		render_set_uniform_int(e_uniform.GLOW, 0)
		render_set_uniform_int(e_uniform.GLOW_TEXTURE, 0)
		render_set_uniform_color(e_uniform.GLOW_COLOR, c_black, 0)
	}
	vbuffer_render(render_weather_vbuffer)
	submit_batch()
	render_world_tl_reset()
}
