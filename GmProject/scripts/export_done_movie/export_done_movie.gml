function export_done_movie(success = true)
{
	if (is_cpp()) motionforge_plugin_render_end()
    render_free()
	
	if (exportmovie_format != "png")
	{
		movie_done()
        if (exportmovie_buffer != null)
            buffer_delete(exportmovie_buffer)
        exportmovie_buffer = null
        if (file_exists_lib(export_filename))
            export_bytes_written = max(0, file_get_size(export_filename))
	}
	
	surface_free(export_surface)
	
	export_surface = null
	window_state = ""
	
	window_taskbar_progress_state_set(e_window_taskbar_state.NOPROGRESS)
	
	render_watermark = false
	render_background = true
	render_hidden = false
	
	timeline_marker = exportmovie_marker_previous
	
	var fn;
	if (exportmovie_format = "png")
    {
        var total = max(1, ceil(((exportmovie_marker_end - exportmovie_marker_start) / max(1, project_tempo)) * exportmovie_framespersecond));
        fn = filename_new_ext(export_filename, "") + "_" + string_repeat("0", string_length(string(total)) - 1) + "1.png"
    }
	else
		fn = export_filename
		
	// Save optional benchmark results
	if (benchmark_exportmovie)
	{
		var totaltime = get_timer() - exportmovie_start;
		exportmovie_benchmark_csv += "All_ms," + string_format(totaltime / 1000, 0, 3)
	
		var file = file_text_open_write(temp_file);
		if (file > -1)
		{
			file_text_write_string(file, exportmovie_benchmark_csv)
			file_text_close(file)
			file_copy_lib(temp_file, export_filename + ".csv")
		}
		
		exportmovie_benchmark_csv = ""
		benchmark_mode = false
	}
	
	if (!success) return 0
    // Alert user
	toast_new(e_toast.POSITIVE, text_get("alert/export_movie") + " · " + export_size(export_bytes_written) + " · " +
        export_clock(floor(max(0, (get_timer() - export_progress_start - export_progress_pause) / 1000000))))
	toast_add_action("alert/export_movie_view", open_url, fn)
	toast_last.dismiss_time = 10
}
