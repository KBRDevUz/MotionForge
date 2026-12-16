function shader_high_fog_fallback_set()
{
	render_set_uniform(e_uniform.VIEW_MATRIX_INV, matrix_inverse_ext(view_matrix))

	var foghaze, fogwind, fogheight, fogdistance;
	foghaze = 0
	if (render_weather_enabled && render_background && app.env_fog_show)
	{
		fogwind = (app.env_wind && app.setting_wind_enable) ? app.env_wind_directional_strength : 0
		foghaze = weather_fog_haze(app.env_weather, app.env_weather_intensity, app.env_weather_climate[1],
			fogwind, weather_seconds(), app.env_weather_seed)
	}
	fogheight = ((app.env_fog_height + block_size * 3 * foghaze) / 1000) * (1 + max(app.env_sunrise_alpha, app.env_sunset_alpha))
	fogdistance = app.project_render_distance * 0.75 * (1 - 0.38 * foghaze)
	render_set_uniform_vec2(e_uniform.FOG, max(1, fogdistance), fogheight)
	render_set_uniform_int(e_uniform.FOG_ENABLED, render_background && app.env_fog_show && app.env_fog_sky)
}
