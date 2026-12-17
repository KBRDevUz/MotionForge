function project_reset(preserve_workspace = "")
{
	log("Resetting project")
    sdk_project_epoch++
    if (is_cpp())
    {
        motionforge_plugin_project_reset()
        if (!startup_error) plugin_sdk_sync_ui()
    }
    var previous_prisma_workspace = project_folder;
	
	if (place_build || place_selection)
		app_place_stop()
	
	project_reset_backup()
	history_clear()
	
	temp_edit = null
	obj_edit = null
	res_edit = null
	tl_edit = null
	tl_edit_amount = 0
	render_preset_edit = null
	
	render_free()
	render_samples = -1
	project_render_pass = e_render_pass.COMBINED
	render_fx_done = false
	render_alpha_hash_force = false
	render_list_default_update = true
	render_world_changed()
	
	lib_preview.update = true
	res_preview.update = true
	
	project_file = ""
	project_folder = ""
	project_changed = false
	project_name = ""
	project_author = ""
	project_description = ""
	project_pack = mc_res
	project_pack_material = mc_res
	project_pack_normal = mc_res
	
	project_video_width = 1280
	project_video_height = 720
	project_video_template = find_videotemplate(project_video_width, project_video_height)
	project_video_keep_aspect_ratio = true
	project_tempo = 24
	project_grid_columns = 3
	project_grid_rows = 3
	view_main.camera = view_camera_work
	view_second.camera = view_camera_active
	
	app_update_step = 0
	
	project_path_tl_array = []
	project_use_path_tl_array = []
	project_ik_part_array = []
	project_inherit_pose_array = []
	
	ds_list_clear(project_model_list)
	
	camera_work_reset()

	// Keep active background music outside the project
	var musicres = null;
	if (bench_music_mode && instance_exists(bench_settings.music_res))
	{
		musicres = bench_settings.music_res
		if (musicres.creator = app)
		{
			with (musicres)
				res_remove_lists()
			
			musicres.creator = bench_settings
		}
	}
	
	log("Destroying instances")
	
	with (obj_template)
		instance_destroy()
	
	with (obj_timeline)
		if (!delete_ready)
			tl_remove_clean()
	
	with (obj_timeline)
		instance_destroy()
	
	var key = ds_map_find_first(render_item_vbuffer_map);
	while (!is_undefined(key))
	{
		vbuffer_destroy(render_item_vbuffer_map[?key])
		key = ds_map_find_next(render_item_vbuffer_map, key)
	}
	ds_map_clear(render_item_vbuffer_map)
	
	with (obj_resource)
		if (id != mc_res && id != musicres)
			instance_destroy()
	
	with (obj_keyframe)
		instance_destroy()
	
	with (obj_marker)
		instance_destroy()
	
	with (mc_res)
	{
		count = 0
		res_clear_pack_res_textures()
	}
	
	texture_page_reset()
    if (is_cpp())
    {
        for (var i = 0; i < array_length(prisma_asset_sessions); i++)
            if (prisma_asset_sessions[i] != preserve_workspace && motionforge_prisma_is_workspace(prisma_asset_sessions[i]))
                motionforge_prisma_discard_workspace(prisma_asset_sessions[i])
        prisma_asset_sessions = []
    }
    if (is_cpp() && previous_prisma_workspace != preserve_workspace && motionforge_prisma_is_workspace(previous_prisma_workspace))
        if (!motionforge_prisma_discard_workspace(previous_prisma_workspace))
            log("Prisma workspace could not be removed; kept for manual recovery", previous_prisma_workspace)

	render_apply_settings(render_default_settings, e_renderer.STANDARD)
	render_apply_settings(render_default_settings, e_renderer.REALISTIC)
	render_apply_settings(render_default_settings, e_renderer.COMMON)
	
	project_render_preset[e_renderer.QUICK] = render_preset_default
	project_render_preset[e_renderer.STANDARD] = render_preset_default
	project_render_preset[e_renderer.REALISTIC] = render_preset_default
	
	project_reset_environment()
	project_update_counts()
	
	timeline.hor_scroll.value = 0
	timeline.ver_scroll.value = 0
	
	action_tl_play_break()
	
	timeline_repeat = false
	timeline_marker = 0
	timeline_marker_previous = -1
	timeline_marker_length = 0
	timeline_length = 0
	timeline_zoom = 16
	timeline_zoom_goal = 16
	
	timeline_camera = null
	timeline_environment = null
	
	tl_camera_effects_reset()
	
	timeline_intervals_show = false
	timeline_interval_size = 24
	timeline_interval_offset = 0
	timeline_record_keyframes = false
	timeline_record_keyframes_frames = 1
	timeline_hide_color_tag = array_create(9, false)
	
	copy_kf_amount = 0
	
	properties.library.list.column_sort = null
	properties.resources.list.column_sort = null
	
	ds_list_clear(tree_list)
	ds_list_clear(tree_visible_list)
	ds_list_clear(project_timeline_list)
	
	app_update_tl_edit()
	
	for (var v = 0; v < e_value.amount; v++)
		value_default[v] = tl_value_default(v)
	
	log("Project resetted")
}
