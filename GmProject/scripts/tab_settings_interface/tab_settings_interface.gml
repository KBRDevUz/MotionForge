function tab_settings_interface()
{
	var dividew = content_width - floor(tab.scroll.needed * 12);
	
    var section = window_state = "home_settings" ? home_settings_index : -1;
    if (section = -1 || section = 1) {
	#region APPEARANCE

	tab_control(16)
	draw_label(text_get("settings/appearance"), dx, dy + 8, fa_left, fa_middle, c_text_tertiary, a_text_tertiary, font_subheading)
	tab_next()
	
	// Keep scale and reset at the top of Appearance, including on 100% DPI displays
	var scalevalue, scaletext, scaleapplied, scalerequested;
	scalevalue = setting_interface_scale_auto ? 0 : setting_interface_scale
	scaleapplied = interface_scale_get()
	scalerequested = setting_interface_scale_auto ? interface_scale_default_get() : setting_interface_scale
	scaletext = setting_interface_scale_auto ? text_get("settings/interface_scale_auto_value") : string(round(setting_interface_scale * 100)) + "%"
	tab_control_menu()
	draw_button_menu("settings/interface_scale", e_menu.LIST, dx, dy, dw, 24, scalevalue, scaletext, action_setting_interface_scale, false, null, null, "", null, null, null, "settings/interface_scale_tip")
	tab_next()

	tab_control(18)
	draw_label(text_get("settings/interface_scale_applied") + ": " + string(round(scaleapplied * 100)) + "%", dx, dy + 9, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_label)
	tab_next()
	if (scaleapplied < scalerequested)
	{
		tab_control(18)
		draw_label(text_get("settings/interface_scale_fit"), dx, dy + 9, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_label)
		tab_next()
	}

	tab_control(34)
	if (draw_button_label("settings/interface_scale_reset", dx, dy, dw))
		action_setting_interface_scale(1)
	tab_next()

	tab_control_switch()
	draw_switch("settings/fullscreen", dx, dy, window_fullscreen_get(), action_setting_fullscreen, "settings/fullscreen_tip")
	tab_next()

	// Color theme
	tab_control_togglebutton(2)
	togglebutton_add("settings/theme/classic", null, theme_classic, setting_theme = theme_classic, action_setting_theme)
	togglebutton_add("settings/theme/light", null, theme_light, setting_theme = theme_light, action_setting_theme)
	togglebutton_add("settings/theme/dark", null, theme_dark, setting_theme = theme_dark, action_setting_theme)
	togglebutton_add("settings/theme/darker", null, theme_darker, setting_theme = theme_darker, action_setting_theme)
	draw_togglebutton("settings/theme", dx, dy, true, true)
	tab_next()
	
	// Accent colors
	var accentboxx, accentboxy, accentboxw, accentboxh;
	accentboxx = dx
	accentboxy = dy + 22
	accentboxw = (dw - (7*4)) / 5
	accentboxh = app.panel_compact ? 24 : 48
	
	tab_control((accentboxh * 2) + 7 + 22)
	draw_label(text_get("settings/accent_color"), dx, accentboxy - 7, fa_left, fa_bottom, c_text_secondary, a_text_secondary, font_label)
	
	for (var i = 0; i < 10; i++)
	{
		if (draw_button_accent(accentboxx, accentboxy, accentboxw, accentboxh, i) && i = 9)
		{
			// Set to custom accent
			colorpicker_show("settings/accent_color", setting_accent_custom, setting_accent_custom, action_setting_accent_custom, accentboxx, accentboxy, accentboxw, accentboxh)
			update_interface_timeout = current_time + 10000
			update_interface_wait = true
		}
		
		accentboxx += accentboxw + 7
		
		if (i = 4)
		{
			accentboxx = dx
			accentboxy += 7 + accentboxh
		}
	}
	tab_next()
	
	dy += 5
	
	// Language
	tab_control_menu()
	draw_button_menu("settings/language", e_menu.LIST, dx, dy, dw, 24, setting_language_filename, text_get("file/language"), null, false, null, null, text_get("file/locale"), null, null)
	tab_next()
	
	tab_control(24)
	if (draw_button_icon("settings/languagefolder", dx, dy, 24, 24, false, icons.FOLDER, null, false, "tooltip/language_folder"))
		open_url(languages_directory)
	draw_button_icon("settings/languageadd", dx + 24 + 4, dy, 24, 24, false, icons.PLUS, language_add, false, "tooltip/language_add")
	tab_next()
	
	tab_control_switch()
	draw_switch("settings/compact", dx, dy, setting_interface_compact, action_setting_interface_compact)
	tab_next()
	
    }
    if (section = -1 || section = 5) {
	tab_control_switch()
	draw_switch("settings/compact_timeline", dx, dy, setting_timeline_compact, action_setting_timeline_compact)
	tab_next()
	
    }
    if (section = -1 || section = 13) {
	tab_control_switch()
	draw_switch("settings/reduced_motion", dx, dy, setting_reduced_motion, action_setting_reduced_motion)
	tab_next()

    }
    if (section = -1 || section = 2) {
	// Home screen
	tab_control_togglebutton()
	togglebutton_add("settings/home_screen/popup", null, false, !setting_home_screen_fullscreen, action_setting_home_screen_fullscreen)
	togglebutton_add("settings/home_screen/fullscreen", null, true, setting_home_screen_fullscreen, action_setting_home_screen_fullscreen)
	draw_togglebutton("settings/home_screen", dx, dy, true, true)
	tab_next()
	
    if (section = 2) {
        tab_control_switch()
        draw_switch("settings/shortcuts_bar", dx, dy, setting_show_shortcuts_bar, action_setting_shortcuts_bar)
        tab_next()
    }
    }
    if (section = -1 || section = 5) {
	#region TIMELINE

	draw_divide(content_x, dy, dividew)
	dy += 12

	tab_control(16)
	draw_label(text_get("settings/timeline"), dx, dy + 8, fa_left, fa_middle, c_text_tertiary, a_text_tertiary, font_subheading)
	tab_next()
	
	// Timeline
	tab_control_switch()
	draw_switch("settings/timeline/auto_scroll", dx, dy, setting_timeline_autoscroll, action_setting_timeline_autoscroll)
	tab_next()
	
	tab_control_switch()
	draw_switch("settings/timeline/select_jump", dx, dy, setting_timeline_select_jump, action_setting_timeline_select_jump)
	tab_next()
	
	tab_control_switch()
	draw_switch("settings/timeline/frame_snap", dx, dy, setting_timeline_frame_snap, action_setting_timeline_frame_snap, "settings/timeline/frame_snap_tip")
	tab_next()
	
    if (section = 5) {
        tab_control_switch()
        draw_switch("settings/timeline/show_markers", dx, dy, setting_timeline_show_markers, action_setting_timeline_show_markers)
        tab_next()
        tab_control_switch()
        draw_switch("settings/timeline/hide_ghosts", dx, dy, setting_timeline_hide_ghosts, action_setting_timeline_hide_ghosts)
        tab_next()
        tab_control_switch()
        draw_switch("settings/timeline/hide_nonanimated", dx, dy, setting_timeline_hide_nonanimated, action_setting_timeline_hide_nonanimated)
        tab_next()
    }
    }
    if (section = -1 || section = 7) {
	tab_control_switch()
	draw_switch("settings/timeline/audio_scrub", dx, dy, setting_timeline_audio_scrub, action_setting_timeline_audio_scrub, "settings/timeline/audio_scrub_tip")
	tab_next()
    if (section = 7)
    {
        tab_control(36)
        if (draw_button_label("settings/audio_export", dx, dy, dw, null, popup_exportmovie.include_audio ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, popup_exportmovie.include_audio ? "Include audio in video" : "Mute video exports"))
        {
            popup_exportmovie.include_audio = !popup_exportmovie.include_audio
            settings_save()
        }
        tab_next()
        tab_control(36)
        if (draw_button_label("settings/audio_reset", dx, dy, dw, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Restore defaults"))
        {
            action_setting_timeline_audio_scrub(true)
            popup_exportmovie.include_audio = true
            settings_save()
        }
        tab_next()
    }
	
    }
    if (section = -1 || section = 3) {
	#region TOOLS

	draw_divide(content_x, dy, dividew)
	dy += 12

	tab_control(16)
	draw_label(text_get("settings/tools"), dx, dy + 8, fa_left, fa_middle, c_text_tertiary, a_text_tertiary, font_subheading)
	tab_next()
	
	// Z is up
	tab_control_switch()
	draw_switch("settings/z_is_up", dx, dy, setting_z_is_up, action_setting_z_is_up)
	tab_next()
	
	// Separate tool modes
	tab_control_switch()
	draw_switch("settings/separate_tool_modes", dx, dy, setting_separate_tool_modes, action_setting_separate_tool_modes, "settings/separate_tool_modes_tip")
	tab_next()
	
    }
    if (section = -1 || section = 4) {
	#region VIEWPORT

	draw_divide(content_x, dy, dividew)
	dy += 12

	tab_control(16)
	draw_label(text_get("settings/viewport"), dx, dy + 8, fa_left, fa_middle, c_text_tertiary, a_text_tertiary, font_subheading)
	tab_next()
		
	// Work camera FOV
	tab_control_dragger()
	draw_dragger("settings/work_camera_fov", dx, dy, dragger_width, setting_work_camera_fov, 1, 5, 135, 45, 1, tab.interface.tbx_work_camera_fov, action_setting_work_camera_fov)
	tab_next()
	
    }
    if (section = -1 || section = 13) {
	// Quick mode shading
	tab_control_switch()
	draw_switch("settings/quick_mode_shading", dx, dy, setting_quick_mode_shading, action_setting_quick_mode_shading)
	tab_next()
	
	// Quick mode anti-aliasing
	tab_control_switch()
	draw_switch("settings/quick_mode_aa", dx, dy, setting_quick_mode_aa, action_setting_quick_mode_aa)
	tab_next()
	
    }
    if (section = -1) {
	// Keep export preview preference across sessions
	tab_control_checkbox()
	if (draw_checkbox("settings/export_preview", dx, dy, setting_export_preview, null))
    {
        setting_export_preview = !setting_export_preview
        settings_save()
    }
	tab_next()

    }
    if (section = -1 || section = 4) {
    if (section = 4)
    {
        tab_control(36)
        if (draw_button_label("settings/rig_overlay", dx, dy, dw, icons.JOINT_SMALL, setting_rig_overlay ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, setting_rig_overlay ? "Hide rig joint overlay" : "Show rig joint overlay"))
        {
            setting_rig_overlay = !setting_rig_overlay
            settings_save()
            view_changed()
        }
        tab_next()
    }
	// Lock mouse
	tab_control_switch()
	draw_switch("settings/camera_lock_mouse", dx, dy, setting_camera_lock_mouse, action_setting_camera_lock_mouse)
	tab_next()
	
    }
    if (section = -1 || section = 3) {
	// Place new objects
	tab_control_switch()
	draw_switch("settings/place_new", dx, dy, setting_place_new, action_setting_place_new)
	tab_next()
    }
}
