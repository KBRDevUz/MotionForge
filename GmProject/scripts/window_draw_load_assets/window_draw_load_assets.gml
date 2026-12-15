function window_draw_load_assets()
{
	// Load assets
	if (!minecraft_assets_load())
	{
		error("error/load_assets")
		game_end()
		return 0
	}
	
	// Background
	draw_clear(c_level_bottom)
	
	if (load_assets_stage = "exit")
	{
		window_taskbar_progress_state_set()
		window_flash()
		
		window_state = (setting_home_screen_fullscreen ? "startup" : "")
		app_startup_interface()
		window_set_min_height(100)
		
		// Deactivate instances for better performance
		instance_deactivate_object(obj_deactivate)
		
		return 0
	}

	window_taskbar_progress_state_set(e_window_taskbar_state.NORMAL)
	
	if (load_assets_stage = "done")
	{
		load_assets_progress = 1
		window_taskbar_progress_value_set(load_assets_progress)
	}

	var wid, hei, xoff, yoff;
	wid = min(load_assets_width, window_width - 48)
	hei = min(load_assets_height, window_height - 48)
	xoff = floor((window_width/2) - (wid/2))
	yoff = floor((window_height/2) - (hei/2))
	
	content_x = xoff
	content_y = yoff
	content_width = wid
	content_height = hei
	
	draw_dropshadow(xoff, yoff, wid, hei, c_black, 1)
	draw_box(xoff, yoff, wid, hei, false, c_level_middle, 1)
	draw_box(xoff, yoff, wid, 3, false, c_accent, 1)
	draw_outline(xoff, yoff, wid, hei, 1, c_border, a_border, true)
	
	// Use the editor's current palette and typography, with the real loading stage
	var progress = clamp(load_assets_progress, 0, 1);
	draw_label("MotionForge", xoff + 24, yoff + 24, fa_left, fa_top, c_text_main, a_text_main, font_heading_big)
	draw_label(text_get("loading/percent", string(floor(progress * 100))), xoff + wid - 24, yoff + 27, fa_right, fa_top, c_accent, 1, font_digits)
	draw_label(text_get("startup/loading_assets", app.setting_minecraft_assets_version), xoff + 24, yoff + 64, fa_left, fa_top, c_text_main, a_text_main, font_label)
	draw_label(text_get("load_assets/" + load_assets_stage), xoff + 24, yoff + 90, fa_left, fa_top, c_text_secondary, a_text_secondary, font_value)
	draw_loading_bar(xoff + 24, yoff + 120, wid - 48, 8, progress, "")
	draw_label(text_get("startup/loading_resources_hint"), xoff + 24, yoff + 148, fa_left, fa_top, c_text_secondary, a_text_secondary, font_caption, -1, wid - 48)
	
	// Present the completed bar before restoring the main window
	if (load_assets_stage = "done")
		load_assets_stage = "exit"

	current_step++
}
