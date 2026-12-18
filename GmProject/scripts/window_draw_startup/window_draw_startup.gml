function window_draw_startup()
{
    if (window_state == "home_marketplace" || window_state == "home_extensions")
    {
        home_draw_marketplace()
        return
    }
    if (window_state = "home_settings")
    {
        home_draw_settings()
        return
    }
	content_x = 0
	content_y = 0
	content_width = window_width
	content_height = window_height
	content_mouseon = app_mouse_box(content_x, content_y, content_width, content_height) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
	
    // Home is a project workspace, not an editor toolbar. Keep all original
    // open/new/recovery actions and the recent-list's own scrolling logic.
    var wide = window_width >= 900 && window_height >= 490;
    var side = wide ? 224 : 0;
    var inset = window_width < 650 ? 14 : 24;
    var mainx = side + inset;
    var mainw = max(1, window_width - side - inset * 2);
    var isproject = project_name != "" || project_changed;
    draw_clear_alpha(c_level_bottom, 1)
    draw_box(side, 0, window_width - side, window_height, false, c_level_middle, 1)

    if (wide)
    {
        draw_box(0, 0, side, window_height, false, c_level_top, 1)
        draw_box(side - 1, 0, 1, window_height, false, c_border, a_border)
        draw_button_surface(12, 14, side - 24, 56, c_level_middle, 1, 8)
        draw_label("MotionForge", 20, 30, fa_left, fa_middle, c_text_main, 1, font_heading)
        draw_label(version_get(), 20, 57, fa_left, fa_middle, c_text_secondary, 1, font_value)
        draw_button_label("home/title", 12, 89, side - 24, icons.ARROW_LEFT, e_button.FILLED)
        if (draw_button_label("toolbar/edit/preferences", 12, 131, side - 24, icons.SETTINGS, e_button.NO_FILL)) window_state = "home_settings";
        if (draw_button_label("home/marketplace", 12, 173, side - 24, icons.ASSET_LIST, e_button.NO_FILL)) { window_state = "home_marketplace"; home_marketplace_page = 0; motionforge_marketplace_refresh(); }
        if (is_cpp() && draw_button_label("home/extensions", 12, 215, side - 24, icons.WAND, e_button.NO_FILL)) { window_state = "home_extensions"; home_marketplace_page = 0; motionforge_marketplace_refresh(); }
        if (is_cpp() && isproject && draw_button_label("home/project_plugins", 12, 257, side - 24, icons.ASSET, e_button.NO_FILL)) plugin_sdk_manage_project();
        if (is_cpp() && motionforge_plugin_ui_has_tools() && draw_button_label("home/plugin_tools", 12, 299, side - 24, icons.SETTINGS, e_button.NO_FILL)) plugin_sdk_ui_tools();
        var bottom = max(341, window_height - 138);
        if (draw_button_label("settings/updates", 12, bottom, side - 24, icons.REFRESH, e_button.NO_FILL)) motionforge_updates_open(!project_changed);
        if (draw_button_label("toolbar/help/about", 12, bottom + 42, side - 24, icons.INFO, e_button.NO_FILL)) popup_show(popup_about);
        if (draw_button_label("home/license", 12, bottom + 84, side - 24, icons.SHIELD, e_button.NO_FILL)) open_url("https://github.com/KBRDevUz/MotionForge/blob/main/LICENSE_AUDIT.md");
        dy = 24
    }
    else
    {
        draw_label("MotionForge", mainx, 24, fa_left, fa_middle, c_text_main, 1, font_heading)
        draw_label(version_get(), window_width - inset, 24, fa_right, fa_middle, c_text_secondary, 1, font_value)
        var smallw = floor((mainw - 16) / 3);
        if (draw_button_label("toolbar/edit/preferences", mainx, 48, smallw, icons.SETTINGS)) window_state = "home_settings";
        if (draw_button_label("home/marketplace", mainx + smallw + 8, 48, smallw, icons.ASSET_LIST)) { window_state = "home_marketplace"; home_marketplace_page = 0; motionforge_marketplace_refresh(); }
        if (draw_button_label("settings/updates", mainx + 2 * (smallw + 8), 48, smallw, icons.REFRESH)) motionforge_updates_open(!project_changed);
        if (is_cpp() && draw_button_label("home/extensions", mainx, 88, smallw, icons.WAND)) { window_state = "home_extensions"; home_marketplace_page = 0; motionforge_marketplace_refresh(); }
        if (draw_button_label("toolbar/help/about", mainx + smallw + 8, 88, smallw, icons.INFO)) popup_show(popup_about);
        if (draw_button_label("home/license", mainx + 2 * (smallw + 8), 88, smallw, icons.SHIELD)) open_url("https://github.com/KBRDevUz/MotionForge/blob/main/LICENSE_AUDIT.md");
        dy = 130
        if (is_cpp() && isproject && draw_button_label("home/project_plugins", mainx, dy, smallw, icons.ASSET)) plugin_sdk_manage_project();
        if (is_cpp() && motionforge_plugin_ui_has_tools() && draw_button_label("home/plugin_tools", mainx + smallw + 8, dy, smallw, icons.SETTINGS)) plugin_sdk_ui_tools();
        if (isproject || (is_cpp() && motionforge_plugin_ui_has_tools())) dy += 40;
    }

    draw_label(text_get("home/title"), mainx, dy + 16, fa_left, fa_middle, c_text_main, 1, font_heading_big)
    var available = motionforge_update_available();
    if (wide && available != "")
        draw_label(text_get("home/update_available", available), window_width - inset, dy + 16, fa_right, fa_middle, c_accent, 1, font_value)
    dy += 48
    // Group frequent actions in a single bordered card.
    draw_control_surface(mainx, dy, mainw, isproject ? 100 : 64, c_level_top, c_border, a_border, 1, 10)
    var actw = floor((mainw - 32) / 2);
    if (draw_button_label("startup/new_project", mainx + 12, dy + 14, actw, icons.FILE_ADD, e_button.FILLED)) action_toolbar_new();
    if (draw_button_label("startup/browse", mainx + 20 + actw, dy + 14, actw, icons.FOLDER, e_button.NORMAL))
        if (action_toolbar_open()) window_state = "";
    if (isproject && draw_button_label("home/resume", mainx + 12, dy + 54, mainw - 24, icons.ARROW_RIGHT, e_button.NORMAL)) window_state = "";
    dy += isproject ? 116 : 80

    var importw = floor((mainw - 8) / 2);
    var stacked = importw < 168;
    if (stacked) importw = mainw;
    if (draw_button_label("startup/import_mineimator", mainx, dy, importw, icons.FILE_IMPORT)) startup_open_source("mineimator");
    if (draw_button_label("startup/import_prisma", mainx + (stacked ? 0 : importw + 8), dy + (stacked ? 36 : 0), importw, icons.ASSET_IMPORT)) startup_open_source("prisma");
    if (draw_button_label("startup/import_blockbench", mainx, dy + (stacked ? 72 : 36), importw, icons.BLOCK)) startup_open_source("blockbench");
    if (draw_button_label("startup/import_mesh", mainx + (stacked ? 0 : importw + 8), dy + (stacked ? 108 : 36), importw, icons.ASSET_IMPORT, e_button.NORMAL, null, e_anchor.LEFT, false, button_padding_x, "OBJ / GLB")) startup_open_source("mesh");
    dy += stacked ? 160 : 88

    // Recent projects retain sort, filter, list/grid and the existing file-open
    // guards. No fixed tile area that hides the bottom of a short display.
    draw_label(text_get("startup/recent_projects"), mainx, dy + 16, fa_left, fa_middle, c_text_main, 1, font_heading)
    if (recent_list_amount == 0)
    {
        dy += 44
        draw_control_surface(mainx, dy, mainw, 68, c_level_top, c_border, a_border, 1, 8)
        draw_image(spr_icons, icons.FOLDER_RECENTS, mainx + mainw / 2, dy + 20, 1, 1, c_text_secondary, a_text_secondary)
        draw_label(text_get("recent/none"), mainx + mainw / 2, dy + 46, fa_center, fa_middle, c_text_secondary, 1, font_value)
        return
    }
    var sortw = button_label_width("startup/sort_by", icons.SORT_DOWN);
    var sortx = window_width - inset - sortw - 42;
    if (draw_button_label("startup/sort_by", sortx, dy, sortw, icons.SORT_DOWN, e_button.NO_FILL))
    {
        menu_settings_set(sortx, dy, "startup/sort_by", 32)
        settings_menu_script = null
    }
    if (settings_menu_name == "startup/sort_by" && settings_menu_ani_type != "hide") current_microani.active.value = true;
    if (draw_button_icon("startup/recentdisplay", window_width - inset - 28, dy + 4, 24, 24, false, recent_display_mode == "grid" ? icons.VIEW_LIST : icons.VIEW_GRID, null, false, recent_display_mode == "grid" ? "tooltip/view_list" : "tooltip/view_grid"))
        recent_display_mode = recent_display_mode == "list" ? "grid" : "list";
    dy += 42
    tab_control(24)
    draw_textfield("recent/search", mainx, dy, mainw, 24, tbx_recent_search, action_recent_search, text_get("recent/search_caption"), "none")
    tab_next()
    dy += 36
    if (recent_list_amount_display == 0)
        draw_label(text_get("recent/search_none"), mainx + mainw / 2, dy + 16, fa_center, fa_middle, c_text_secondary, 1, font_value)
    else
    {
        var listheight = max(0, window_height - dy - 12);
        if (listheight > 0)
        {
            tab_control(listheight)
            draw_recent(mainx, dy, mainw, listheight, mainw < 260 ? "list" : recent_display_mode)
            tab_next()
        }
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
		case "mesh":
			filter = "3D mesh (*.obj; *.glb)|*.obj;*.glb"
			break
		case "blockbench":
			filter = "Blockbench|*.bbmodel"
			break
		default:
			return false
	}
	fn = file_dialog_open(filter, "", folder, kind = "mesh" ? "Import OBJ / GLB mesh" : text_get("startup/import_" + kind))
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


// Full Home workspace; package details and actions no longer require a modal.
function home_draw_marketplace()
{
    draw_clear_alpha(c_level_middle, 1)
    content_x = 0
    content_y = 0
    content_width = window_width
    content_height = window_height
    content_mouseon = app_mouse_box(0, 0, window_width, window_height) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
    var extensions = window_state == "home_extensions";
    var margin = window_width >= 800 ? 28 : 12;
    var mainw = max(1, window_width - margin * 2);
    var xx = margin;
    draw_box(0, 0, window_width, 64, false, c_level_top, 1)
    if (draw_button_label("home/market/back", xx, 14, min(108, mainw), icons.ARROW_LEFT, e_button.NORMAL, null, e_anchor.LEFT, false, 6, "Home"))
        window_state = "startup";
    if (mainw >= 250)
        draw_label(extensions ? "Extensions" : "Marketplace", window_width / 2, 31, fa_center, fa_middle, c_text_main, 1, font_heading_big)
    var bw = max(1, floor((mainw - 12) / 3));
    if (draw_button_label("home/market/browse", xx, 80, bw, null, extensions ? e_button.NORMAL : e_button.FILLED, null, e_anchor.LEFT, false, 6, "Browse plugins"))
    { window_state = "home_marketplace"; home_marketplace_page = 0; motionforge_marketplace_refresh(); }
    if (draw_button_label("home/market/installed", xx + bw + 6, 80, bw, null, extensions ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 6, "Installed"))
    { window_state = "home_extensions"; home_marketplace_page = 0; motionforge_marketplace_refresh(); }
    if (draw_button_label("home/market/local", xx + (bw+6)*2, 80, bw, null, e_button.NORMAL, null, e_anchor.LEFT, false, 6, "Install package"))
    { motionforge_marketplace_action("local", ""); plugin_sdk_sync_ui(); }
    if (draw_button_label("home/market/refresh", xx, 120, bw, null, e_button.NORMAL, null, e_anchor.LEFT, false, 6, "Refresh"))
        motionforge_marketplace_refresh();
    if (draw_button_label("home/market/publish", xx + bw + 6, 120, bw, null, e_button.NORMAL, null, e_anchor.LEFT, false, 6, "Publish plugin"))
        open_url("https://s270.surkhandc2.uz/publish");
    if (draw_button_label("home/market/appearance", xx + (bw+6)*2, 120, bw, null, e_button.NORMAL, null, e_anchor.LEFT, false, 6, "Appearance tools"))
    { window_state = "startup"; plugin_sdk_open("ui"); }
    draw_set_font(font_value)
    draw_label(string_limit(motionforge_marketplace_status(), mainw), xx, 164, fa_left, fa_middle, c_text_secondary, 1, font_value)
    var rows = [];
    for (var i = 0; i < motionforge_marketplace_count(); i++)
        if (!extensions || motionforge_marketplace_field(i,"installed") == "yes") array_push(rows,i);
    var columns = mainw >= 720 ? 2 : 1;
    var cell = max(1, floor((mainw - (columns-1)*12)/columns));
    var height = 126;
    var visible = max(columns, floor(max(0, window_height - 222) / height) * columns);
    var pages = max(1, ceil(array_length(rows)/visible));
    home_marketplace_page = clamp(home_marketplace_page,0,pages-1);
    clip_begin(xx, 180, mainw, max(1, window_height - 230))
    if (array_length(rows) == 0)
        draw_label("No packages to display. Refresh or install a local package.", xx, 200, fa_left, fa_middle, c_text_secondary, 1, font_value)
    for (var j = 0; j < visible; j++)
    {
        var at = home_marketplace_page * visible + j;
        if (at >= array_length(rows)) break;
        var entry = rows[at], bx = xx + (j mod columns)*(cell+12), by = 184 + floor(j/columns)*height;
        var ident = motionforge_marketplace_field(entry,"id");
        var installed = motionforge_marketplace_field(entry,"installed") == "yes";
        var active = motionforge_marketplace_field(entry,"enabled") == "yes";
        var update = motionforge_marketplace_field(entry,"update") == "yes";
        draw_control_surface(bx,by,cell,height-8,c_level_top,c_border,a_border,1,8)
        draw_set_font(font_heading)
        draw_label(string_limit(motionforge_marketplace_field(entry,"name"),cell-20),bx+10,by+15,fa_left,fa_middle,c_text_main,1,font_heading)
        draw_set_font(font_caption)
        draw_label(string_limit(motionforge_marketplace_field(entry,"author")+" · "+motionforge_marketplace_field(entry,"version"),cell-20),bx+10,by+35,fa_left,fa_middle,c_text_secondary,1,font_caption)
        draw_label(string_limit(motionforge_marketplace_field(entry,"description"),cell-20),bx+10,by+57,fa_left,fa_middle,c_text_secondary,1,font_caption)
        var actionw = max(1, floor((cell-28)/2));
        if (draw_button_label("home/market/action/"+ident,bx+10,by+76,actionw,null,e_button.FILLED,null,e_anchor.LEFT,false,4,installed && !update ? (active?"Disable":"Enable") : (update?"Update":"Install")))
        {
            motionforge_marketplace_action(installed && !update ? "enable" : "install", ident);
            plugin_sdk_sync_ui();
        }
        if (installed && draw_button_label("home/market/remove/"+ident,bx+16+actionw,by+76,actionw,null,e_button.NORMAL,null,e_anchor.LEFT,false,4,"Uninstall"))
        { motionforge_marketplace_action("uninstall",ident); plugin_sdk_sync_ui(); }
    }
    clip_end()
    if (draw_button_label("home/market/previous",xx,max(0,window_height-42),min(100,bw),null,e_button.NORMAL,null,e_anchor.LEFT,home_marketplace_page==0,4,"Previous"))
        home_marketplace_page--;
    if (draw_button_label("home/market/next",xx+mainw-min(100,bw),max(0,window_height-42),min(100,bw),null,e_button.NORMAL,null,e_anchor.LEFT,home_marketplace_page>=pages-1,4,"Next"))
        home_marketplace_page++;
    draw_label(string(home_marketplace_page+1)+" / "+string(pages),window_width/2,max(0,window_height-25),fa_center,fa_middle,c_text_secondary,1,font_value)
}


// Home settings are a full-screen workspace; the editor's existing per-panel
// controls are retained, not duplicated in a parallel settings store.
function action_home_settings_search(query)
{
    home_settings_query = string_lower(query)
    home_settings_page = 0
    home_settings_nav = true
}

function home_draw_settings()
{
    draw_clear_alpha(c_level_middle, 1)
    var names = ["General", "Appearance", "Workspace", "Editor", "Viewport", "Timeline", "Rendering", "Audio", "Import / Export", "Keyboard shortcuts", "Lumi Agentic", "Recovery", "Updates", "Performance", "Storage", "Advanced", "Animation", "Rigging", "Physics", "Materials", "Providers", "Plugins", "SDK6", "Privacy", "Diagnostics"];
    var keys = ["mode spawn camera", "theme accent language scale fullscreen", "home layout shortcut guides", "place tools axis", "camera fov overlays grid mouse", "frame marker ghost snap", "watermark render preview", "audio scrub", "minecraft assets scenery", "keys shortcuts controls", "provider model reasoning privacy diagnostics", "backup restore autosave", "version channel", "shading antialias motion", "project folder", "unlimited program mode", "frame snap select keyframe", "skeleton bone joint overlay", "simulation bake frames defaults", "material preview shading lighting", "connect models provider API", "install enable manage", "SDK6 contribution project UI profile", "sharing permissions AI credentials", "provider discovery connection build"];
    var glyphs = [icons.SETTINGS_SMALL, icons.BRUSH_SMALL, icons.VIEW_GRID, icons.WAND, icons.VIEW_LIST, icons.KEYBOARD_SMALL, icons.BRUSH_SMALL, icons.SETTINGS_SMALL, icons.ASSET_IMPORT, icons.KEYBOARD_SMALL, icons.WAND, icons.FOLDER_RECENTS, icons.REFRESH, icons.SETTINGS_SMALL, icons.FOLDER, icons.SHIELD, icons.KEYBOARD_SMALL, icons.JOINT_SMALL, icons.SETTINGS_SMALL, icons.BRUSH_SMALL, icons.WAND, icons.ASSET, icons.SHIELD, icons.SHIELD, icons.INFO];
    var wide = window_width >= 700;
    var side = wide ? 226 : window_width;
    var showmenu = wide || home_settings_nav;
    content_x = 0
    content_y = 0
    content_width = window_width
    content_height = 60
    content_mouseon = app_mouse_box(0, 0, window_width, 60) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
    draw_box(0, 0, window_width, 60, false, c_level_top, 1)
    if (draw_button_label("home/title", 12, 12, 88, icons.ARROW_LEFT))
    {
        settings_save()
        window_state = "startup"
        return
    }
    if (window_width >= 420)
        draw_label(text_get("toolbar/edit/preferences"), window_width / 2, 30, fa_center, fa_middle, c_text_main, 1, font_heading)
    if (!wide && !showmenu && draw_button_label("settings/category/back", window_width - 116, 12, 104, icons.VIEW_LIST, e_button.NORMAL, null, e_anchor.LEFT, false, 6, "Categories"))
        home_settings_nav = true
    if (showmenu)
    {
        content_x = 0
        content_y = 60
        content_width = side
        content_height = max(1, window_height - 60)
        content_mouseon = app_mouse_box(0, 60, side, content_height) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
        draw_box(0, 60, side, content_height, false, c_level_top, 1)
        draw_box(side - 1, 60, 1, content_height, false, c_border, a_border)
        draw_textfield("settings/search", 12, 74, side - 24, 30, home_settings_searchbox, action_home_settings_search, "Search settings", "none")
        var matches = [];
        var order = [0, 1, 2, 3, 4, 5, 16, 17, 18, 19, 6, 7, 8, 9, 10, 20, 21, 22, 13, 14, 11, 12, 23, 15, 24];
        for (var i = 0; i < array_length(order); i++)
        {
            var entry = order[i];
            if (home_settings_query = "" || string_pos(home_settings_query, string_lower(names[entry] + " " + keys[entry])) > 0)
                array_push(matches, entry)
        }
        var pagesize = max(1, floor((window_height - 156) / 38));
        var pagecount = max(1, ceil(array_length(matches) / pagesize));
        home_settings_page = clamp(home_settings_page, 0, pagecount - 1)
        if (array_length(matches) = 0)
            draw_label("No matching settings", 12, 132, fa_left, fa_middle, c_text_secondary, 1, font_value)
        for (var row = 0; row < pagesize; row++)
        {
            var idx = row + home_settings_page * pagesize;
            if (idx >= array_length(matches)) break;
            var section = matches[idx];
            if (draw_button_label("settings/section/" + string(section), 10, 114 + row * 38, side - 20, glyphs[section], section = home_settings_index ? e_button.FILLED : e_button.NO_FILL, null, e_anchor.LEFT, false, 7, names[section]))
            {
                home_settings_index = section
                settings.scroll.value = 0
                home_settings_nav = false
            }
        }
        if (pagecount > 1)
        {
            if (draw_button_icon("settings/nav/prev", 12, window_height - 36, 26, 26, false, icons.ARROW_LEFT, null, home_settings_page = 0))
                home_settings_page--
            draw_label(string(home_settings_page + 1) + " / " + string(pagecount), side / 2, window_height - 23, fa_center, fa_middle, c_text_secondary, 1, font_value)
            if (draw_button_icon("settings/nav/next", side - 38, window_height - 36, 26, 26, false, icons.ARROW_RIGHT, null, home_settings_page >= pagecount - 1))
                home_settings_page++
        }
    }
    if (!wide && showmenu) return;
    var left = wide ? side : 0;
    content_x = left + 12
    content_y = 110
    content_width = max(1, window_width - content_x - 12)
    content_height = max(1, window_height - 122)
    draw_label(string_limit(names[home_settings_index], content_width), content_x + 10, 83, fa_left, fa_middle, c_text_main, 1, font_heading)
    content_tab = settings
    content_direction = e_scroll.VERTICAL
    panel_compact = false
    content_mouseon = app_mouse_box(content_x, content_y, content_width, content_height) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
    clip_begin(content_x, content_y, content_width, content_height)
    panel_draw_content()
    clip_end()
}

// Called by panel_draw_content, with its native layout/scroll state.
function home_settings_content()
{
    var section = home_settings_index;
    if (section = 0 || section = 6 || section = 8 || section = 11 || section = 12 || section = 14 || section = 15)
        tab_settings_program()
    else if (section = 9)
        tab_settings_controls()
    else if (section = 10 || section = 20 || section = 23 || section = 24)
    {
        tab_control(38)
        if (is_cpp() && draw_button_label("settings/ai/open", dx, dy, dw, icons.WAND, e_button.FILLED, null, e_anchor.LEFT, false, 8, "Open " + (section = 10 ? "Lumi request settings" : (section = 20 ? "provider connections" : (section = 23 ? "privacy settings" : "provider diagnostics")))))
            motionforge_ai_settings_page(section = 10 ? 1 : (section = 20 ? 0 : (section = 23 ? 2 : 3)))
        tab_next()
    }
    else if (section = 16)
    {
        tab_control_switch()
        draw_switch("settings/timeline/frame_snap", dx, dy, setting_timeline_frame_snap, action_setting_timeline_frame_snap)
        tab_next()
        tab_control_switch()
        draw_switch("settings/timeline/select_jump", dx, dy, setting_timeline_select_jump, action_setting_timeline_select_jump)
        tab_next()
        tab_control(36)
        if (draw_button_label("settings/animation_reset", dx, dy, dw, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Restore defaults"))
        {
            action_setting_timeline_frame_snap(false)
            action_setting_timeline_select_jump(true)
            settings_save()
        }
        tab_next()
    }
    else if (section = 17)
    {
        tab_control(36)
        if (draw_button_label("settings/rig_overlay", dx, dy, dw, icons.JOINT_SMALL, setting_rig_overlay ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, setting_rig_overlay ? "Hide rig joint overlay" : "Show rig joint overlay"))
        {
            setting_rig_overlay = !setting_rig_overlay
            settings_save()
            view_changed()
        }
        tab_next()
        tab_control(36)
        if (draw_button_label("settings/rig_reset", dx, dy, dw, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Restore defaults"))
        {
            setting_rig_overlay = false
            settings_save()
            view_changed()
        }
        tab_next()
    }
    else if (section = 18)
    {
        tab_control(28)
        draw_label_value(dx, dy, dw, 24, "Default bake length", string(setting_physics_bake_frames) + " frames")
        tab_next()
        var choices = [30, 60, 120, 240, 480, 900];
        for (var k = 0; k < array_length(choices); k++)
        {
            tab_control(36)
            if (draw_button_label("settings/physics_frames/" + string(choices[k]), dx, dy, dw, null, setting_physics_bake_frames = choices[k] ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, string(choices[k]) + " frames"))
            {
                setting_physics_bake_frames = choices[k]
                settings_save()
            }
            tab_next()
        }
        tab_control(36)
        if (draw_button_label("settings/physics_reset", dx, dy, dw, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Restore defaults"))
        {
            setting_physics_bake_frames = 120
            settings_save()
        }
        tab_next()
    }
    else if (section = 19)
    {
        tab_control_switch()
        draw_switch("settings/quick_mode_shading", dx, dy, setting_quick_mode_shading, action_setting_quick_mode_shading)
        tab_next()
        tab_control(36)
        if (draw_button_label("settings/materials_reset", dx, dy, dw, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Restore preview defaults"))
        {
            action_setting_quick_mode_shading(true)
            settings_save()
        }
        tab_next()
    }
    else if (section = 21 || section = 22)
    {
        if (is_cpp())
        {
            if (section = 22)
            {
                tab_control(28)
                draw_label_value(dx, dy, dw, 24, "Plugin SDK", "6")
                tab_next()
            }
            tab_control(38)
            if (draw_button_label("home/extensions", dx, dy, dw, icons.ASSET, e_button.FILLED, null, e_anchor.LEFT, false, 8, "Manage installed plugins"))
            {
                window_state = "home_extensions"
                home_marketplace_page = 0
                motionforge_marketplace_refresh()
            }
            tab_next()
            if (project_name != "" || project_changed)
            {
                tab_control(36)
                if (draw_button_label("home/project_plugins", dx, dy, dw, icons.ASSET, e_button.NORMAL))
                    plugin_sdk_manage_project()
                tab_next()
            }
            if (section = 22)
            {
                tab_control(36)
                if (draw_button_label("settings/sdk6_profiles", dx, dy, dw, icons.SETTINGS, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "SDK6 workspace profiles"))
                    plugin_sdk_open("ui")
                tab_next()
            }
        }
    }
    else
        tab_settings_interface()
}
