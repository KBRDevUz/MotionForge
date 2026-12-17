function toolbar_draw()
{
	content_x = 0
	content_y = 0
	content_width = window_width
	content_height = toolbar_size
	content_mouseon = (app_mouse_box(content_x, content_y, content_width, content_height) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon)
	
	dx = content_x + 10
	dy = content_y
	
	// Background
	draw_box(content_x, content_y, content_width, content_height, false, c_level_top, 1)
	draw_divide(content_x, content_y + content_height, content_width)
	
	// Primary navigation comes first; extensions never displace core menus.
	var padding = 3;
	var editor = (window_state = "");
	var menus = ["toolbar/file"];
	var symbols = [icons.FOLDER];
	if (editor)
	{
		array_push(menus, "toolbar/edit")
		array_push(symbols, icons.PENCIL)
	}
	if (editor || window_state = "world_import")
	{
		array_push(menus, "toolbar/export")
		array_push(symbols, icons.FILE_EXPORT)
	}
	array_push(menus, "toolbar/view")
	array_push(symbols, icons.VIEWPORT_SECONDARY)
	array_push(menus, "toolbar/help")
	array_push(symbols, icons.HELP_CIRCLE)
	var rightedge = content_width - 10;
	if (!setting_advanced_mode)
		rightedge -= button_label_width("toolbar/simple_mode", null, button_padding_x, font_value) + 8
	
	draw_set_font(font_value)
	var fullwidth = 0;
	for (var i = 0; i < array_length(menus); i++)
		fullwidth += string_width(text_get(menus[i])) + 42 + padding
	var homewid = editor ? string_width(text_get("home/title")) + 46 : 0;
	var compact = fullwidth + homewid + padding > rightedge - dx;
	var menuwid = compact ? toolbar_compact_width(rightedge - dx, array_length(menus) + editor, padding) : 0;
	if (editor)
	{
		if (compact) homewid = menuwid;
		draw_control_surface(dx, dy + 2, homewid, toolbar_size - 4, c_level_middle, c_accent, .75, 1, 6)
		if (compact ? draw_button_icon("home/title", dx, dy, homewid, toolbar_size, false, icons.ARROW_LEFT) : draw_button_label("home/title", dx, dy, homewid, icons.ARROW_LEFT, e_button.TOOLBAR, null, e_anchor.LEFT, false, 4))
		{
			action_tl_play_break()
			if (settings.show) tab_close(settings)
			window_state = "startup"
			return 0;
		}
		tip_set(text_get("home/title"), dx, dy, homewid, toolbar_size)
		dx += homewid + padding
	}
	for (var i = 0; i < array_length(menus); i++)
	{
		draw_set_font(font_value)
		content_capwid = compact ? menuwid : string_width(text_get(menus[i])) + 42;
		toolbar_draw_button(menus[i], dx, dy, content_capwid, true, symbols[i], compact)
		dx += content_capwid + padding
	}

	// Optional tools stay accessible from Home / Plugin actions in compact mode.
	if (editor && is_cpp())
	{
        var aiwid = 136;
        if (rightedge - dx >= aiwid + 8)
        {
            if (draw_button_label("editor/ai_chat", dx, dy, aiwid, icons.WAND, e_button.TOOLBAR, null, e_anchor.LEFT, false, 4, "Lumi Agentic"))
                action_motionforge_ai_chat()
            dx += aiwid + padding
        }
		var extensionwid = button_label_width("home/extensions", icons.WAND, 8, font_value);
		if (rightedge - dx > extensionwid + 8)
		{
			draw_divide_vertical(dx + 2, dy + 5, toolbar_size - 10)
			dx += 8
			if (draw_button_label("home/extensions", dx, dy, extensionwid, icons.WAND, e_button.TOOLBAR))
				plugin_sdk_open()
			dx += extensionwid + padding
		}
		var pluginwid = button_label_width("home/project_plugins", icons.ASSET, 8, font_value);
		if (rightedge - dx > pluginwid + 8)
		{
			if (draw_button_label("home/project_plugins", dx, dy, pluginwid, icons.ASSET, e_button.TOOLBAR)) plugin_sdk_manage_project()
			dx += pluginwid + padding
		}
		var toolswid = button_label_width("home/plugin_tools", icons.SETTINGS, 8, font_value);
		if (rightedge - dx > toolswid + 8 && motionforge_plugin_ui_has_tools())
		{
			if (draw_button_label("home/plugin_tools", dx, dy, toolswid, icons.SETTINGS, e_button.TOOLBAR)) plugin_sdk_ui_tools()
			dx += toolswid + padding
		}
		var particlewid = button_label_width("home/particles", icons.ASSET_ADD, 8, font_value);
		if (rightedge - dx > particlewid + 8)
		{
			if (draw_button_label("home/particles", dx, dy, particlewid, icons.ASSET_ADD, e_button.TOOLBAR))
			{
				plugin_sdk_runtime_snapshot()
				var presetfile = motionforge_particle_preset();
				if (presetfile != "") asset_load(presetfile)
			}
			dx += particlewid + padding
		}
	}

	// Workspace contributions are cached by the host and appear as real toolbar buttons.
	// More buttons remain available in Plugin actions, even when the window is narrow.
	
	if (window_state == "" && is_cpp())
	{
		for (var slot = 0; slot < 3; slot++)
		{
			var label = motionforge_plugin_workspace_label(slot);
			if (label == "") break;
			var key = motionforge_plugin_workspace_key(slot);
			draw_set_font(font_value)
			var buttonwid = min(150, string_width(label) + 24);
			if (rightedge - dx < buttonwid + 12) break;
			if (slot == 0)
			{
				draw_box(dx + 4, dy + 7, 1, toolbar_size - 14, false, c_border, a_border)
				dx += 10
			}
			if (draw_button_label("workspace/" + key, dx, dy, buttonwid, null, e_button.TOOLBAR, null, e_anchor.LEFT, false, 10, label))
			{
				plugin_sdk_open("", key);
				return 0;
			}
			dx += buttonwid + padding;
		}
	}

	dx += 8
	draw_set_font(font_value)
	if (rightedge - dx >= string_width(text_get("toolbar/backup")))
		draw_label(text_get("toolbar/backup"), dx, dy + toolbar_size / 2, fa_left, fa_middle, c_text_secondary, a_text_secondary * clamp(backup_text_ani, 0, 1), font_value)

	// "Simple mode" button label
	if (!setting_advanced_mode)
	{
		if (draw_button_label("toolbar/simple_mode", content_x + content_width - 10, dy, null, null, e_button.TOOLBAR, null, fa_right))
		{
			if (trial_version)
			{
				popup_show(popup_upgrade)
				popup_upgrade.page = 1
				popup_upgrade.open_advanced = true
			}
			else
				popup_show(popup_advanced)
		}
	}
}



// Fit core navigation before optional SDK commands.
function toolbar_compact_width(available, count, gap)
{
	return max(1, min(34, floor((available - gap * count) / max(1, count))))
}
