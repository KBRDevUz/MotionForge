function window_draw_startup()
{
    if (window_state == "home_marketplace" || window_state == "home_extensions")
    {
        home_draw_marketplace()
        return
    }
    if (window_state = "home_settings")
    {
        draw_clear_alpha(c_level_middle, 1)
        var side = window_width >= 820 ? 218 : 0;
        var twocolumn = side == 0 && window_width < 540;
        content_x = side + 20
        content_y = side > 0 ? 76 : (twocolumn ? 166 : 132)
        content_width = max(1, window_width - content_x - 20)
        content_height = max(1, window_height - content_y - 16)
        content_tab = settings
        content_direction = e_scroll.VERTICAL
        panel_compact = false
        content_mouseon = app_mouse_box(content_x, content_y, content_width, content_height) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
        clip_begin(content_x, content_y, content_width, content_height)
        panel_draw_content()
        clip_end()
        if (side > 0)
        {
            draw_box(0, 64, side, window_height - 64, false, c_level_top, 1)
            content_mouseon = app_mouse_box(0, 64, side, window_height - 64) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
            var names = [text_get("settings/program"), text_get("settings/interface"), text_get("settings/controls")];
            var settingsicons = [icons.SETTINGS_SMALL, icons.BRUSH_SMALL, icons.KEYBOARD_SMALL];
            for (var i = 0; i < min(3, settings.category_amount); i++)
                if (draw_button_label("settings/nav/" + string(i), 12, 82 + i * 42, side - 24, settingsicons[i], settings.category[i].show ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, names[i]))
                {
                    for (var k = 0; k < settings.category_amount; k++) settings.category[k].show = k == i;
                    settings.scroll.value = 0;
                }
            if (is_cpp() && draw_button_label("settings/ai/open", 12, 222, side - 24, icons.WAND, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Lumi Agentic"))
                motionforge_ai_settings()
        }
        else
        {
            content_mouseon = app_mouse_box(0, 64, window_width, twocolumn ? 94 : 60) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon
            var navcols = twocolumn ? 2 : 4;
            var tabw = max(1, floor((window_width - 24 - (navcols - 1) * 4) / navcols));
            var smallnames = [text_get("settings/program"), text_get("settings/interface"), text_get("settings/controls")];
            for (var i = 0; i < min(3, settings.category_amount); i++)
                if (draw_button_label("settings/mobile/" + string(i), 12 + (i mod navcols) * (tabw + 4), 78 + floor(i / navcols) * 34, tabw, null, settings.category[i].show ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 5, smallnames[i]))
                {
                    for (var k = 0; k < settings.category_amount; k++) settings.category[k].show = k == i;
                    settings.scroll.value = 0;
                }
            if (is_cpp() && draw_button_label("settings/ai/mobile", 12 + (3 mod navcols) * (tabw + 4), 78 + floor(3 / navcols) * 34, tabw, icons.WAND, e_button.NORMAL, null, e_anchor.LEFT, false, 5, "Lumi AI")) motionforge_ai_settings();
        }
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
