function render_free()
{
	if (render_weather_vbuffer != null)
		vbuffer_destroy(render_weather_vbuffer)
	render_weather_vbuffer = null
	render_weather_key = ""
	weather_render_free()
	if (render_frost_sprite != null && sprite_exists(render_frost_sprite))
		sprite_delete(render_frost_sprite)
	render_frost_sprite = null
	render_frost_warned = false
	if (render_brand_sprite != null && sprite_exists(render_brand_sprite))
		sprite_delete(render_brand_sprite)
	render_brand_sprite = null
	render_brand_index = -1

	render_surface_pool_save()

	for (var i = 0; i < ds_list_size(render_surface_pool_list); i++)
		render_surface_pool_free(render_surface_pool_list[|i])
	
	ds_list_clear(render_surface_pool_list)
	
	render_surface_pool_current = null
	render_surface_pool_clear()

	// Render passes are transient and are cleared at the start of each render
	surface_free(render_pass_surf)
	render_pass_surf = null
	
	for (var pass = 0; pass < array_length(render_pass_surfs); pass++)
		surface_free(render_pass_surfs[pass])
	
	render_pass_surfs = array_create(e_render_pass.amount, null)
	
	// Final viewport and selection surfaces have their own ownership.
	// A new project must not present an old project's cached output.
	render_target = null
	render_view_current = null
	render_samples = -1
	render_samples_done = false
	with (obj_view)
	{
		if (surface_exists(surface)) surface_free(surface)
		if (surface_exists(surface_select)) surface_free(surface_select)
		surface = null
		surface_select = null
		surface_free(surface_gizmos)
		surface_free(surface_gizmos_temp)
		surface_gizmos = null
		surface_gizmos_temp = null
	}
	
	view_changed()
}
