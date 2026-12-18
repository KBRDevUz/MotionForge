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
	// Custom watermark
	tab_control_switch()
	draw_button_collapse("settings/watermark", collapse_map[?"settings/watermark"], action_setting_watermark_custom, setting_watermark_custom, "settings/watermark")
	tab_next()
	
	if (setting_watermark_custom && collapse_map[?"settings/watermark"])
	{
		tab_collapse_start()
		
		// Image location
		var dir = "../" + directory_name(setting_watermark_fn) + filename_name(setting_watermark_fn);
		
		if (setting_watermark_fn = "")
			dir = text_get("settings/watermark/none")
		
		tab_control(40)
		draw_label_value(dx, dy, dw - 56, 40, text_get("settings/watermark/image_location"), dir, true)
		if (draw_button_icon("settings/watermark/import", dx + dw - (24 + 4 + 24), dy + 8, 24, 24, false, icons.ASSET_IMPORT, null, false, "tooltip/import_watermark_image"))
			action_setting_watermark_import()
		if (draw_button_icon("settings/watermark/reset", dx + dw - 24, dy + 8, 24, 24, false, icons.RESET, null, setting_watermark_fn = "", "tooltip/reset_watermark_image"))
			action_setting_watermark_reset()
		tab_next()
		
		// Alignment
		dy += label_height + 6
		draw_label(text_get("settings/watermark/alignment"), dx, dy, fa_left, fa_bottom, c_text_tertiary, a_text_tertiary, font_label)
		dy += 8
		
		var dwold, dxold;
		dwold = dw
		dxold = dx
		
		dw = floor(dw/2 - 4)
		
		// Horizontal
		tab_control_togglebutton()
		togglebutton_add("settings/watermark/left", icons.ALIGN_LEFT, "left", setting_watermark_halign = "left", action_setting_watermark_halign)
		togglebutton_add("settings/watermark/center", icons.ALIGN_CENTER, "center", setting_watermark_halign = "center", action_setting_watermark_halign)
		togglebutton_add("settings/watermark/right", icons.ALIGN_RIGHT, "right", setting_watermark_halign = "right", action_setting_watermark_halign)
		draw_togglebutton("settings/watermark/halign", dx, dy, false)
		
		dx += (dw + 8)
		
		// Vertical
		togglebutton_add("settings/watermark/top", icons.ALIGN_TOP, "top", setting_watermark_valign = "top", action_setting_watermark_valign)
		togglebutton_add("settings/watermark/center", icons.ALIGN_MIDDLE, "center", setting_watermark_valign = "center", action_setting_watermark_valign)
		togglebutton_add("settings/watermark/bottom", icons.ALIGN_BOTTOM, "bottom", setting_watermark_valign = "bottom", action_setting_watermark_valign)
		draw_togglebutton("settings/watermark/valign", dx, dy, false)
		tab_next()
		
		dx = dxold
		dw = dwold
		
		// Padding
		tab_control_meter()
		draw_meter("settings/watermark/padding", dx, dy, dw, round(setting_watermark_padding * 100), 0, 100, 0, 1, tab.program.tbx_watermark_padding, action_setting_watermark_padding)
		tab_next()
		
		// Scale
		tab_control_meter()
		draw_meter("settings/watermark/scale", dx, dy, dw, round(setting_watermark_scale * 100), 0, 100, 33, 1, tab.program.tbx_watermark_scale, action_setting_watermark_scale)
		tab_next()
		
		// Opacity
		tab_control_meter()
		draw_meter("settings/watermark/opacity", dx, dy, dw, round(setting_watermark_opacity * 100), 0, 100, 100, 1, tab.program.tbx_watermark_opacity, action_setting_watermark_opacity)
		tab_next()
		
		tab_collapse_end()
	}
	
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
