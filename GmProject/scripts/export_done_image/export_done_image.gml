function export_done_image(success = true)
{
	if (is_cpp()) motionforge_plugin_render_end()
    render_free()
	
	surface_free(export_surface)
	
	export_surface = null
	window_state = ""
	
	window_taskbar_progress_state_set()
	
	render_watermark = false
	render_background = true
	render_hidden = false
	
	if (!success || benchmark_mode)
		return 0

	// Alert user
	var bytes = file_exists_lib(export_filename) ? max(0, file_get_size(export_filename)) : 0;
    toast_new(e_toast.POSITIVE, text_get("alert/export_image") + " · " + export_size(bytes) + " · " +
        export_clock(floor(max(0, (get_timer() - export_progress_start - export_progress_pause) / 1000000))))
	toast_add_action("alert/export_image_view", open_url, export_filename)
	toast_last.dismiss_time = 10
}
