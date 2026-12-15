function physics_bake_refresh(marker)
{
	timeline_marker = marker
	with (obj_timeline)
	{
		keyframe_value_cache_valid = false
		tl_update_values()
		update_matrix = true
	}
	tl_update_matrix()
	tl_update_length()
	app_update_tl_edit()
	project_update_counts()
	view_changed()
}
