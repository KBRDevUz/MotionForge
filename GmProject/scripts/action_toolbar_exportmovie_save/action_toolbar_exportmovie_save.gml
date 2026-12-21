function cinematic_export_audio_issue(lastframe, includehidden)
{
    with (obj_timeline)
    {
        if (type != e_tl_type.AUDIO_TRACK || (hide && !includehidden))
            continue
        for (var k = 0; k < ds_list_size(keyframe_list); k++)
        {
            var kf = keyframe_list[|k], snd = kf.value[e_value.SOUND_OBJ];
            if (kf.position >= lastframe || kf.value[e_value.SOUND_VOLUME] <= 0 || kf.value[e_value.SOUND_PITCH] <= 0 || snd = null)
                continue
            // The end of a missing source is unknown; fail explicitly rather
            // than silently omitting a potentially overlapping audible clip.
            if (!snd.ready || snd.sound_samples <= 0)
                return "Audio is unavailable: " + snd.filename + " (track " + display_name + ", frame " + string(kf.position) + ")"
        }
    }
    return ""
}

function action_toolbar_exportmovie_save()
{
    if (!render_watermark_prepare())
    {
        show_message("MotionForge export branding is missing. Repair the installation.")
        return 0
    }
    // Live cloth/hair has history-dependent preview state. Deterministic
    // movie/PNG sequences must consume a baked vertex cache instead.
    with (obj_timeline)
    {
        if (mesh_motion_is_live(model_mesh_motion_payload) && (!hide || app.popup_exportmovie.include_hidden))
        {
            show_message("Live mesh simulation is enabled on "+display_name+". Open Cloth / Hair mesh physics and bake the current settings before exporting a sequence.")
            return 0
        }
    }
    var plannedend = timeline_region_end != null ? timeline_region_end : timeline_length;
    if (popup_exportmovie.format != "png" && popup_exportmovie.include_audio)
    {
        var problem = cinematic_export_audio_issue(plannedend,popup_exportmovie.include_hidden);
        if (problem != "")
        {
            log("Audio export preflight blocked",problem)
            show_message(problem + "\nRestore the source in Asset Manager, mute the clip, or disable audio export.")
            return 0
        }
    }
	var fn;
	switch (popup_exportmovie.format)
	{
		case "mp4":	fn = file_dialog_save_movie_mp4(project_name); break
		case "mov":	fn = file_dialog_save_movie_mov(project_name); break
		case "wmv":	fn = file_dialog_save_movie_wmv(project_name); break
		default:	fn = file_dialog_save_movie_png(project_name); break
	}
	
	if (fn = "")
		return 0
	
	// Start rendering
	export_filename = fn
	exportmovie_marker_previous = timeline_marker
	exportmovie_format = popup_exportmovie.format
	exportmovie_framespersecond = popup_exportmovie.framespersecond
	exportmovie_renderer = popup_exportmovie.renderer
	exportmovie_current_sound = null
	
	if (timeline_region_start != null)
	{
		exportmovie_marker_start = timeline_region_start
		exportmovie_marker_end = timeline_region_end
	}
	else
	{
		exportmovie_marker_start = 0
		exportmovie_marker_end = timeline_length
	}
	
	if (exportmovie_format != "png")
	{
		// Video encoders require even dimensions for YUV 4:2:0
		exportmovie_width = ceil(project_video_width / 2) * 2
		exportmovie_height = ceil(project_video_height / 2) * 2

		var fmt = popup_exportmovie.format;
		if (fmt = "wmv")
			fmt = "asf"
		
		log("Export movie", fn)
		log("Format", exportmovie_format)
		log("Framerate", exportmovie_framespersecond)
		log("Audio", string_yes_no(popup_exportmovie.include_audio))
		log("Renderer", renderer_name_list[exportmovie_renderer])
		log("Size", exportmovie_width, exportmovie_height)
		
		movie_set(exportmovie_width, exportmovie_height, movie_bit_rate, exportmovie_framespersecond, popup_exportmovie.include_audio)
		
		var err = movie_start(fn, fmt);
		if (err < 0)
		{
			log("Error when exporting, error code", err)
			error("error/export_movie")
			
			render_hidden = false
			render_watermark = false
			return 0
		}
		
		// Add sounds
		if (popup_exportmovie.include_audio)
		{
			with (obj_resource)
			{
				if (type = e_res_type.SOUND)
					sound_file_id = -1
			}

			with (obj_timeline)
			{
				if (hide && !popup_exportmovie.include_hidden)
					continue
					
				// Reset step for advanced user for it's VFX editing & making it consistent
				modifier_shake_step = 0
					
				if (type != e_tl_type.AUDIO_TRACK)
					continue
					
				for (var k = 0; k < ds_list_size(keyframe_list); k++)
				{
					with (keyframe_list[|k])
					{
						if (value[e_value.SOUND_OBJ] != null &&
							value[e_value.SOUND_VOLUME] > 0 && value[e_value.SOUND_PITCH] > 0 &&
							position < app.exportmovie_marker_end)
						{
							var snd = value[e_value.SOUND_OBJ];
							if (!snd.ready || snd.sound_samples <= 0)
							{
								movie_done()
								log("Audio export blocked: source unavailable", snd.filename)
								show_message("Audio is unavailable: " + snd.filename + "\nRestore or relink this file, or disable audio export.")
								return 0
							}
							if (tl_keyframe_length(id) <= 0 || position + tl_keyframe_length(id) <= app.exportmovie_marker_start)
								continue
							if (snd.sound_file_id < 0)
							{
								if (!is_cpp())
								{
									if (snd.sound_buffer != null)
										buffer_save(snd.sound_buffer, snd.temp_file)
								}
								else
									app.exportmovie_current_sound = snd.sound_index
								snd.sound_file_id = movie_audio_file_add(snd.temp_file)
								app.exportmovie_current_sound = null
								if (snd.sound_file_id < 0)
								{
									movie_done()
									log("Audio encoder rejected source", snd.filename)
									log("Error adding audio file, error code", snd.sound_file_id)
									show_message("Audio export failed for: " + snd.filename + "\nSee the log for the encoder error, or disable audio export.")
									return 0
								}
							}
							var ret = movie_audio_sound_add(
								value[e_value.SOUND_OBJ].sound_file_id, 
								max(0, position - app.exportmovie_marker_start) / app.project_tempo, 
								value[e_value.SOUND_VOLUME], 
								value[e_value.SOUND_PITCH], 
								value[e_value.SOUND_START] + max(0, app.exportmovie_marker_start - position) / app.project_tempo, 
								value[e_value.SOUND_END]
							);
							
							if (ret < 0)
							{
								movie_done()
								
								log("Error adding sound, error code", ret)
								error("error/export_movie")
								return 0
							}
						}
					}
				}
			}
		}
		
		if (!is_cpp())
			exportmovie_buffer = buffer_create(exportmovie_width * exportmovie_height * 4, buffer_fixed, 4)
		
		render_background = true
	}
	else
	{
		log("Export image sequence", fn)
		log("Framerate", exportmovie_frame_rate)
		log("Renderer", renderer_name_list[exportmovie_renderer])
		log("Size", project_video_width, project_video_height)
		
		render_background = !popup_exportmovie.remove_background
	}
	
	render_hidden = popup_exportmovie.include_hidden
	render_watermark = true
	
	exportmovie_start = get_timer()
	exportmovie_frame_last_time = exportmovie_start
	exportmovie_frame = 0
	export_start("export_movie")
	
	if (benchmark_exportmovie)
	{
		benchmark_mode = true
		exportmovie_benchmark_csv = "Frame,Animate_ms,Render_ms,Surface_ms,Export_ms\n"
	}
	
	timeline_marker = exportmovie_marker_start
	
	// Trigger/update animations
	action_tl_play_start()
	app_update_animate()
}
