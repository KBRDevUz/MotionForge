function export_start(state)
{
	if (is_cpp())
    {
        plugin_sdk_runtime_snapshot()
        if (!motionforge_plugin_render_begin(!trial_version && !benchmark_mode && (state == "export_image" || (state == "export_movie" && exportmovie_format == "png"))))
            return 0
    }
    window_state = state
	export_preview_visible = setting_export_preview
	
	export_surface = null
	export_sample = 0
    export_progress_start = get_timer()
    export_escape_time = 0
    export_progress_pause = 0
    export_bytes_written = 0
    export_bytes_poll = 0
    export_eta_rate = 0
    export_eta_poll = export_progress_start
    export_eta_work = 0
	export_sample_rate_start = get_timer()
	export_sample_rate_count = 0
	export_samples_per_second = 0
	
	render_samples = -1
	
	if (view_main.renderer = e_renderer.REALISTIC)
		view_main.renderer = e_renderer.STANDARD
	
	if (view_second.renderer = e_renderer.REALISTIC)
		view_second.renderer = e_renderer.STANDARD
	
	benchmark_animate_total_time = 0
	benchmark_render_total_time = 0
	benchmark_surface_total_time = 0
	benchmark_export_total_time = 0
}
