/// @desc Draws deterministic screen-space precipitation on a finished opaque frame.
/// This overlay does not enter geometry, depth, picking or sample buffers.

function render_weather()
{
	if (!render_weather_enabled || !render_background || render_pass != e_render_pass.COMBINED ||
		(env_weather != "rain" && env_weather != "snow") || !surface_exists(render_target))
		return 0

	var rain, count, seconds, scale, wid, hei, speed, drift, color, alpha;
	rain = (env_weather = "rain")
	wid = surface_get_width(render_target)
	hei = surface_get_height(render_target)
	if (wid <= 0 || hei <= 0)
		return 0

	scale = max(0.5, hei / 720)
	count = clamp(round(wid / 1280 * (rain ? 180 : 120)), 24, 512)
	seconds = timeline_marker / max(1, project_tempo)
	speed = rain ? 0.85 : 0.11
	drift = rain ? 0.10 : 0.035
	color = rain ? make_color_rgb(190, 211, 231) : c_white

	// Deterministic positions without changing the scene RNG
	render_set_projection_ortho(0, 0, wid, hei, 0)
	matrix_set(matrix_world, MAT_IDENTITY)
	gpu_set_ztestenable(false)
	surface_set_target(render_target)
	{
		gpu_set_blendmode_ext_sepalpha(bm_src_alpha, bm_inv_src_alpha, bm_one, bm_inv_src_alpha)
		draw_primitive_begin(pr_trianglelist)
		for (var i = 0; i < count; i++)
		{
			var seedx, seedy, layer, xx, yy, radius, length, offset, posx, posy;
			seedx = ((i * 7919 + 263) mod 10007) / 10007
			seedy = ((i * 3571 + 149) mod 10009) / 10009
			layer = 0.5 + ((i * 37) mod 101) / 100
			posx = seedx + seconds * drift * layer
			posy = seedy + seconds * speed * layer
			if (!rain)
				posx += sin(seconds * 1.4 + i * 0.7) * 0.018
			xx = (posx - floor(posx)) * wid
			yy = (posy - floor(posy)) * hei
			radius = max(1, round(scale * layer * (rain ? 0.7 : 2)))
			length = rain ? max(2, round(14 * scale * layer)) : radius * 2
			offset = rain ? round(length * drift / speed) : 0
			alpha = rain ? (0.16 + layer * 0.10) : (0.35 + layer * 0.25)
			draw_vertex_color(xx, yy, color, alpha)
			draw_vertex_color(xx + radius, yy, color, alpha)
			draw_vertex_color(xx + offset + radius, yy + length, color, alpha)
			draw_vertex_color(xx, yy, color, alpha)
			draw_vertex_color(xx + offset + radius, yy + length, color, alpha)
			draw_vertex_color(xx + offset, yy + length, color, alpha)
		}
		draw_primitive_end()
		gpu_set_blendmode(bm_normal)
	}
	surface_reset_target()
}
