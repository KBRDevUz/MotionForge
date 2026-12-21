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
	
	// Primary navigation comes first.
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

	if (editor && is_cpp() && rightedge - dx >= 34)
	{
		if (draw_button_icon("editor/command_palette",dx,dy,32,toolbar_size,false,icons.WAND))
			action_cinematic_command_palette()
		if (app_mouse_box(dx,dy,32,toolbar_size))
			tip_set("Command palette · Ctrl+Shift+P",dx,dy,32,toolbar_size)
		dx += 32 + padding
	}

    if (editor && is_cpp() && rightedge - dx >= 34)
    {
        if (draw_button_icon("editor/studio_workspace",dx,dy,32,toolbar_size,false,icons.ASSET))
            action_cinematic_studio("director")
        if (app_mouse_box(dx,dy,32,toolbar_size))
            tip_set("Cinematic Workspace",dx,dy,32,toolbar_size)
        dx += 32 + padding
    }

    if (editor && is_cpp() && rightedge - dx >= 34)
    {
        if (draw_button_icon("editor/character_studio",dx,dy,32,toolbar_size,false,icons.JOINT_SMALL))
            action_character_studio()
        if (app_mouse_box(dx,dy,32,toolbar_size))
            tip_set("Character Studio · face rigs and ears",dx,dy,32,toolbar_size)
        dx += 32 + padding
    }

	// Lumi remains accessible through Ctrl+L in compact mode.
	if (editor && is_cpp())
	{
        var aiwid = 136;
        if (rightedge - dx >= aiwid + 8)
        {
            if (draw_button_label("editor/ai_chat", dx, dy, aiwid, icons.WAND, e_button.TOOLBAR, null, e_anchor.LEFT, false, 4, "Lumi Agentic"))
                action_motionforge_ai_chat()
            dx += aiwid + padding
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
