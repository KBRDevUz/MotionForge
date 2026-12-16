function window_draw_startup()
{
    if (window_state = "home_settings")
    {
        draw_clear_alpha(c_level_middle, 1)
        content_x = max(12, floor((window_width - 800) / 2))
        content_y = 64
        content_width = min(800, window_width - 24)
        content_height = max(1, window_height - 64)
        content_tab = settings
        content_direction = e_scroll.VERTICAL
        panel_compact = false
        content_mouseon = app_mouse_box(content_x, content_y, content_width, content_height) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
        panel_draw_content()
        content_x = 0
        content_y = 0
        content_width = window_width
        content_height = 64
        content_mouseon = app_mouse_box(0, 0, window_width, 64) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
        draw_box(0, 0, window_width, 64, false, c_level_top, 1)
        if (draw_button_label("home/title", 16, 14, 112))
        {
            settings_save()
            window_state = "startup"
        }
        draw_label(text_get("toolbar/edit/preferences"), window_width / 2, 32, fa_center, fa_middle, c_text_main, 1, font_heading)
        return
    }
	content_x = 0
	content_y = 0
	content_width = window_width
	content_height = window_height
	content_mouseon = app_mouse_box(content_x, content_y, content_width, content_height) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
	
	// Draw background
	var headersize = 144;
	draw_clear_alpha(c_level_middle, 1)
	draw_pattern(0, headersize, window_width, window_height - headersize)
	
	// Header
	draw_box(0, 0, window_width, headersize, false, c_level_top, 1)
	draw_divide(0, headersize, window_width)
	
	// Logo
	draw_label("MotionForge", window_width / 2, headersize / 2 - 12, fa_center, fa_middle, c_text_main, 1, font_heading_big)
	
	// Version
	var trial = (trial_version ? " " + text_get("startup/trial") : "");
	draw_button_text(text_get("startup/version", version_get() + trial), (window_width / 2) - 50, floor(headersize / 2 + 24), popup_switch, popup_about)
	
	dy = headersize + 18
	dw = min(window_width - 48, 1008)
    var navx = (window_width-dw)/2;
    var navwid = floor((dw-24)/4);
    if (draw_button_label("toolbar/edit/preferences", navx, dy, navwid, null))
        window_state = "home_settings"
    if (draw_button_label("settings/updates", navx+navwid+8, dy, navwid, null))
        motionforge_updates_open(!project_changed)
    if (draw_button_label("home/marketplace", navx+2*(navwid+8), dy, navwid, null))
    {
        motionforge_marketplace_open()
        plugin_sdk_sync_ui()
    }
    if (draw_button_label("toolbar/help/about", navx+3*(navwid+8), dy, navwid, null))
        popup_show(popup_about)
    dy += 42
    if (draw_button_label("home/license", navx, dy, navwid, null))
        open_url("https://github.com/KBRDevUz/MotionForge/blob/main/LICENSE_AUDIT.md")
    if (project_name != "" || project_changed)
        if (draw_button_label("home/resume", navx+navwid+8, dy, max(navwid, 144), null, e_button.FILLED))
            window_state = ""
    if (is_cpp())
    {
        if (draw_button_label("home/extensions",navx+2*(navwid+8),dy,navwid,null)) plugin_sdk_open("ui");
        if (motionforge_plugin_ui_has_tools() && draw_button_label("home/plugin_tools",navx+3*(navwid+8),dy,navwid,null)) plugin_sdk_ui_tools();
    }
    dy += 40
    if (is_cpp() && (project_name != "" || project_changed))
    {
        if (draw_button_label("home/project_plugins",navx,dy,max(navwid,144),null)) plugin_sdk_manage_project();
        dy += 40
    }
    var available = motionforge_update_available();
    if (available != "")
        draw_label(text_get("home/update_available", available), window_width-24, dy+16, fa_right, fa_middle, c_accent, 1, font_value)
    dy += 48
	
	// No recent projects text
	if (recent_list_amount = 0)
	{
		draw_label(text_get("recent/none"), window_width / 2, dy, fa_center, fa_middle, c_accent, 1, font_heading_big)
		dy += 48
	}
	
	// Draw buttons
	var newprojectwidth, browsewidth, centerx;
	newprojectwidth = button_label_width("startup/new_project", icons.FILE)
	browsewidth = button_label_width("startup/browse", icons.FOLDER)
	centerx = round((window_width / 2) - ((browsewidth + newprojectwidth) / 2))
	
	if (ds_list_size(recent_list) > 0)
		dx = (window_width / 2) + (dw / 2)
	else
		dx = centerx + (browsewidth + 24 + newprojectwidth)
	
	// New project
	dx -= newprojectwidth
	if (draw_button_label("startup/new_project", dx, dy, null, icons.FILE))
	{
        action_toolbar_new()
	}
	
	if (recent_list_amount > 0)
		dx -= 12 + browsewidth
	else
		dx = centerx
	
	// Browse
	if (draw_button_label("startup/browse", dx, dy, null, icons.FOLDER, e_button.NORMAL))
	{
		if (action_toolbar_open())
			window_state = ""
	}
	
	// List style
	if (recent_list_amount > 0)
	{
		if (draw_button_icon("startup/recentdisplay", dx - 24 - 8, dy + 4, 24, 24, false, recent_display_mode = "grid" ? icons.VIEW_LIST : icons.VIEW_GRID, null, false, recent_display_mode = "grid" ? "tooltip/view_list" : "tooltip/view_grid"))
		{
			if (recent_display_mode = "list")
				recent_display_mode = "grid"
			else
				recent_display_mode = "list"
		}
	}
	
	// Source-specific project and asset workflows are also available when
	// there are no recent projects, not just in the optional startup popup.
	dy += 44
	var importx = (window_width - dw) / 2;
	var importwidth = floor((dw - 16) / 3);
	var stacked = importwidth < 172;
	if (stacked)
		importwidth = dw
	if (draw_button_label("startup/import_mineimator", importx, dy, importwidth, icons.FILE, e_button.NORMAL))
		startup_open_source("mineimator")
	if (draw_button_label("startup/import_prisma", importx + (stacked ? 0 : importwidth + 8), dy + (stacked ? 36 : 0), importwidth, icons.FILE, e_button.NORMAL))
		startup_open_source("prisma")
	if (draw_button_label("startup/import_blockbench", importx + (stacked ? 0 : 2 * (importwidth + 8)), dy + (stacked ? 72 : 0), importwidth, icons.FILE, e_button.NORMAL))
		startup_open_source("blockbench")
	dy += stacked ? 120 : 48

	// Show recent projects
	if (recent_list_amount > 0)
	{
		// Recent project grid/list button
		dx -= (12 + 28)
		
		dx = (window_width / 2) - (dw / 2)
		
		draw_set_font(font_heading)
		
		// Recent projects label
		draw_label(text_get("startup/recent_projects"), dx, dy + 16, fa_left, fa_middle, c_accent, 1)
		
		var labelwid = string_width(text_get("startup/recent_projects"));
		
		if (draw_button_label("startup/sort_by", dx + labelwid + 16, dy, null, icons.SORT_DOWN, e_button.NO_FILL))
		{
			menu_settings_set(dx + labelwid + 16, dy, "startup/sort_by", 32)
			settings_menu_script = null
		}
		
		if (settings_menu_name = "startup/sort_by" && settings_menu_ani_type != "hide")
			current_microani.active.value = true
		
		dy += 40
		tab_control(24)
		draw_textfield("recent/search", dx, dy, 240, 24, tbx_recent_search, action_recent_search, text_get("recent/search_caption"), "none")
		tab_next()
		dy += 32
		
		// No searched projects text
		if (recent_list_amount > 0 && recent_list_amount_display = 0)
		{
			draw_label(text_get("recent/search_none"), window_width / 2, dy, fa_center, fa_middle, c_accent, 1, font_heading_big)
			//dy += 48
		}
		
		var listheight;
		if (recent_display_mode = "list")
			listheight = min(max(0, window_height - dy), 28 + min(ds_list_size(recent_list), 8) * 44)
		else
			listheight = min(max(0, window_height - dy), ceil(recent_list_amount / 4) * 256)
		
		if (listheight > 0)
		{
			tab_control(listheight)
			draw_recent(dx, dy, dw, listheight)
			tab_next()
		}
	}
	else
	{
		// Jonathan splash
		var midx, midy;
		midx = snap(window_width / 2, 2)
		midy = snap((2 * headersize) + ((window_height - (2 * headersize)) / 2), 2)
		
		// Only draw splash if it fits well on screen
		if ((midy + (sprite_get_height(spr_jonathan_splash) / 2)) <= window_height)
			draw_image(spr_jonathan_splash, 0, midx, midy)
	}
}


// Project files replace the current scene using its unsaved-work guard;
// model/clip/object files are inserted immediately via native asset import.
function startup_open_source(kind)
{
	var filter, folder, fn, extension, result;
	folder = setting_project_folder
	switch (kind)
	{
		case "mineimator":
			filter = "Mine-imator|*.miproject;*.miobject;*.mimodel;*.miparticles;*.mproj;*.object"
			break
		case "prisma":
			filter = "Prisma3D|*.prisma;*.proj;*.pobject;*.pclip"
            var prismroot = motionforge_prisma_workspace_root();
            if (prismroot != "")
                folder = prismroot
			break
		case "blockbench":
			filter = "Blockbench|*.bbmodel"
			break
		default:
			return false
	}
	fn = file_dialog_open(filter, "", folder, text_get("startup/import_" + kind))
	if (fn = "")
		return false
	extension = string_lower(filename_ext(fn))
	if (extension = ".miproject" || extension = ".mproj" || extension = ".prisma" || extension = ".proj")
		result = action_toolbar_open(fn)
	else
		result = asset_load(fn)
	if (result)
		window_state = ""
	return result
}

