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
		if (window_state = "startup" || window_state = "")
			log("MotionForge startup UI ready")
		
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
	wid = max(1, min(load_assets_width, window_width - 48))
	hei = max(1, min(load_assets_height, window_height - 48))
	xoff = floor((window_width/2) - (wid/2))
	yoff = floor((window_height/2) - (hei/2))
	
	content_x = xoff
	content_y = yoff
	content_width = wid
	content_height = hei
	
	// At high UI scale or on small screens, keep all drawn content in the card.
	var compact = wid < 400 || hei < 180;
	var pad = compact ? 12 : 24;
	var titley = compact ? 12 : 24;
	var phasey = compact ? 48 : 90;
	var bary = compact ? min(hei - 22, 76) : 120;
	draw_dropshadow(xoff, yoff, wid, hei, c_black, 1)
	draw_control_surface(xoff, yoff, wid, hei, c_level_top, c_border, a_border, 1, 12)
	if (!compact)
		draw_button_surface(xoff + 20, yoff + 20, 4, 34, c_accent, 1, 2)
	
	// Use the editor's current palette and typography, with the real loading stage
	var progress = clamp(load_assets_progress, 0, 1);
	var titlex = xoff + (compact ? pad : 34);
	clip_begin(titlex, yoff + titley, max(1, xoff + wid - pad - 70 - titlex), 32)
	draw_label("MotionForge", titlex, yoff + titley, fa_left, fa_top, c_text_main, a_text_main, compact ? font_heading : font_heading_big)
	clip_end()
	draw_label(text_get("loading/percent", string(floor(progress * 100))), xoff + wid - pad, yoff + titley + 3, fa_right, fa_top, c_accent, 1, font_digits)
	if (!compact)
		draw_label(text_get("startup/loading_assets", app.setting_minecraft_assets_version), xoff + pad, yoff + 64, fa_left, fa_top, c_text_main, a_text_main, font_label)
	draw_label(text_get("load_assets/" + load_assets_stage), xoff + pad, yoff + phasey, fa_left, fa_top, c_text_secondary, a_text_secondary, font_value, -1, max(1, wid - 2 * pad))
	draw_loading_bar(xoff + pad, yoff + bary, max(1, wid - 2 * pad), 12, progress, "")
	if (!compact)
		draw_label(text_get("startup/loading_resources_hint"), xoff + 24, yoff + 148, fa_left, fa_top, c_text_secondary, a_text_secondary, font_caption, -1, wid - 48)
	
	// Present the completed bar before restoring the main window
	if (load_assets_stage = "done")
		load_assets_stage = "exit"

	current_step++
}

