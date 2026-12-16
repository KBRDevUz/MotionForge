function app_startup()
{
	startup_error = true
	recovery_startup_pending = false
	startup_open_pending = ""
    prisma_asset_sessions = []
    sdk_ui_palette = []
    sdk_ui_base_theme = null
    sdk_project_epoch = 0
	
	if (!lib_startup())
		return false
	
	texture_startup()
	
	if (!file_lib_startup())
		return false
	
	if (!file_exists_lib(legacy_file))
		return missing_file(legacy_file)
	
	if (!file_exists_lib(language_file))
		return missing_file(language_file)
	
	vertex_format_startup()
	if (!shader_startup())
		return false
	
	if (!legacy_startup())
		return false
	
	app_startup_lists()
	app_startup_collapse()
	app_startup_micro_animations()
	app_startup_window()
	app_startup_themes()
	app_startup_fonts()
	app_startup_interface_lists()
	app_startup_keybinds()
	app_startup_recent()
	
	toasts_startup()
	json_startup()
	settings_startup()
	project_startup()
	camera_startup()
	render_startup()
	
	minecraft_game_startup()
	if (!minecraft_assets_startup())
		return false
	
	startup_error = false
    plugin_sdk_sync_ui()
	if (is_cpp() && !benchmark_mode)
		startup_open_pending = motionforge_startup_file()
	recovery_startup_pending = is_cpp() && !benchmark_mode && (startup_open_pending = "" || string_lower(filename_ext(startup_open_pending)) = ".mfplugin" || string_lower(filename_ext(startup_open_pending)) = ".mfsettings" || string_lower(filename_ext(startup_open_pending)) = ".mfrequest")
	motionforge_updates_startup()
	
	return true
}

