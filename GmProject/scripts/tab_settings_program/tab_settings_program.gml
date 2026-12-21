function tab_settings_program()
{
    var section = window_state = "home_settings" ? home_settings_index : -1;
    if (section = -1) {
    tab_control_button_label()
    if (is_cpp() && draw_button_label("settings/ai/open_program", dx, dy, dw, icons.WAND, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Lumi Agentic settings"))
        motionforge_ai_settings()
    tab_next()
    }

    if (section = -1 || section = 0 || section = 15) {
	// Program mode
	tab_control_togglebutton()
	togglebutton_add("settings/mode/simple", null, false, !setting_advanced_mode, action_setting_program_mode)
	togglebutton_add("settings/mode/advanced", null, true, setting_advanced_mode, action_setting_program_mode)
	draw_togglebutton("settings/mode", dx, dy, true, true)
	tab_next()
	
	draw_tooltip_label(setting_advanced_mode ? "settings/mode/advanced_tip" : "settings/mode/simple_tip", icons.INFO, e_toast.INFO)

    }
    if (section = -1 || section = 12) {
	// GitHub update channels and safe installation
	tab_control(34)
	if (draw_button_label("settings/updates", dx, dy, dw))
	{
		with (app)
			settings_save()
		motionforge_updates_open(!app.project_changed)
	}
	tab_next()
	
    }
    if (section = -1 || section = 6) {
	// Render-frame preview visibility (also switchable with P during export)
	tab_control(34)
	if (draw_checkbox("settings/export_preview", dx, dy, setting_export_preview, null))
	{
		setting_export_preview = !setting_export_preview
		settings_save()
	}
	tab_next()

    }
    if (section = -1 || section = 8) {
	// Minecraft assets version
	tab_control_menu()
	draw_button_menu("settings/minecraft_version", e_menu.LIST, dx, dy, dw, 24, setting_minecraft_assets_version, setting_minecraft_assets_version, action_setting_minecraft_assets_version, false, null, null, "", c_white, c_white)
	tab_next()
	
    }
    if (section = -1 || section = 11) {
	// Backups
	if (is_cpp())
	{
		tab_control(34)
		if (draw_button_label("recovery/open", dx, dy, dw))
		{
			with (app)
				project_recovery_open()
		}
		tab_next()
	}

	tab_control_switch()
	draw_button_collapse("settings/backup", collapse_map[?"settings/backup"], action_setting_backup, setting_backup, "settings/backup")
	tab_next()
	
	if (setting_backup && collapse_map[?"settings/backup"])
	{
		tab_collapse_start()
		
		tab.program.tbx_backup_time.suffix = text_get("settings/backup_time_minutes")
		
		tab_control_dragger()
		draw_dragger("settings/backup_time", dx, dy, dragger_width, setting_backup_time, 0.1, 1, 120, 3, 1, tab.program.tbx_backup_time, action_setting_backup_time)
		tab_next()
		
		tab_control_dragger()
		draw_dragger("settings/backup_amount", dx, dy, dragger_width, setting_backup_amount, 0.1, 1, 20, 5, 1, tab.program.tbx_backup_amount, action_setting_backup_amount)
		tab_next()
		
		tab_collapse_end()
	}
	
    if (section = 11) {
        tab_control(38)
        if (draw_button_label("settings/recovery/reset", dx, dy, dw, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Restore backup defaults"))
        { action_setting_backup(true); action_setting_backup_time(3, 0); action_setting_backup_amount(5, 0); settings_save(); }
        tab_next()
    }
    }
    if (section = -1 || section = 6) {
	// Export branding is applied by the export compositor.
	tab_control(44)
	draw_label_value(dx, dy, dw, 40, "Export branding", "By MotionForge (required)", true)
	tab_next()

    }
    if (section = -1 || section = 0) {
	// Spawn cameras
	tab_control_switch()
	draw_switch("settings/spawn_cameras", dx, dy, setting_spawn_cameras, action_setting_spawn_cameras)
	tab_next()
	
    }
    if (section = -1 || section = 8) {
	// Remove edges on large scenery
	tab_control_switch()
	draw_switch("settings/scenery_remove_edges", dx, dy, setting_scenery_remove_edges, action_setting_scenery_remove_edges, "settings/scenery_remove_edges_tip")
	tab_next()

	// Replace ground with large scenery
	tab_control_switch()
	draw_switch("settings/scenery_replace_ground", dx, dy, setting_scenery_replace_ground, action_setting_scenery_replace_ground, "settings/scenery_replace_ground_tip")
	tab_next()
	
    }
    if (section = 14)
    {
        tab_control(44)
        draw_label_value(dx, dy, dw, 40, "Project folder", setting_project_folder, true)
        tab_next()
        if (is_cpp())
        {
            tab_control(38)
            if (draw_button_label("settings/storage/choose", dx, dy, dw, icons.FOLDER_EDIT, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Choose project folder"))
            {
                var chosen = motionforge_choose_project_folder(setting_project_folder);
                if (chosen != "" && directory_exists_lib(chosen))
                {
                    action_setting_project_folder(chosen)
                    settings_save()
                }
            }
            tab_next()
        }
        tab_control(38)
        if (draw_button_label("settings/storage/folder", dx, dy, dw, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Restore default project folder"))
            { action_setting_project_folder(projects_directory_get()); directory_create_lib(setting_project_folder); settings_save(); }
        tab_next()
    }
    if (section = -1 || section = 15) {
	// Unlimited values (Advanced mode only)
	if (setting_advanced_mode)
	{
		tab_control_switch()
		draw_switch("settings/unlimited_values", dx, dy, setting_unlimited_values, action_setting_unlimited_values)
		tab_next()
	}
    }
}
