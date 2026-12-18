function panel_draw_content()
{
	var minw, minh, maxh, dividew;
	minw = 288
	minh = 160
	maxh = 0
	
	dx = content_x + 12
	dy = content_y + 14
	dw = content_width - 24
	dh = content_height
	tab = content_tab
	dividew = content_width
	
	if (content_direction = e_scroll.VERTICAL)
	{
		if (tab.scroll.needed)
		{
			dividew -= 12
			dw -= 12
		}
		
		dy -= tab.scroll.value
	}
	else
	{
		dh -= 30 * tab.scroll.needed
		dx -= tab.scroll.value
	
		// Minimum height
		if (dh < minh)
		{
			if (tab.panel != panel_map[?"bottom"])
				dy -= minh - dh
			dh = minh
		}
	}
	
	if (tab.scroll.needed && content_mouseon && tab != timeline)
		window_scroll_focus = string(tab.scroll)
	
	dx_start = dx
	dy_start = dy
	dw_start = dw
	dh_start = dh
	
	if (window_state = "home_settings" && tab = settings)
    {
        home_settings_content()
        maxh = max(0, dy - dy_start)
    }
    else if (!tab.script)
	{
		var columns, cat, catamount, c;
		catamount = 0
		for (c = 0; c < tab.category_amount; c++)
		{
			if (tab.category[c].enabled)
			{
				// Advanced mode only
				if (!setting_advanced_mode && tab.category[c] = frame_editor.item)
					continue
				
				cat[catamount] = tab.category[c]
				catamount++
			}
		}
		
		columns = 1
		dw = ceil((dw - 8 * (columns - 1)) / columns)
		c = 0
		
		dy = dy_start
		dh = dh_start
		
		dy -= 8
		
        // A stable identity card replaces guessing which object the inspector edits.
        if ((tab = frame_editor || tab = timeline_editor) && tl_edit != null && dw >= 84)
            panel_draw_inspector_summary(catamount)

		// Content at top of categories
		if (tab.header_script)
		{
			script_execute(tab.header_script)
			maxh = max(dy - dy_start, maxh)
		}
		
		for (var col = 0; col < columns; col++)
		{
			// Number of categories in this column
			var cats = max(1, round(catamount / columns));
			if (col = columns - 1)
				cats = catamount - c
			
			repeat (cats)
			{
				tab_control(28)
				draw_subheader(cat[c], content_x + 4, dy, dividew - 8, 28)
				tab_next(false)
				
				// Draw contents
				if (cat[c].show && cat[c].script)
				{
					dy += 8
					script_execute(cat[c].script)
					dy += 8
				}
				
				if (c < catamount - 1 && cat[c].show && cat[c].script)
				{
					draw_divide(content_x, dy, dividew - 1)
					dy += 8
				}
				
				maxh = max(dy - dy_start, maxh)
				c++
			}
		}
	}
	else
	{
		script_execute(tab.script)
		maxh = dy - dy_start
	}
	
	if (tab != timeline)
	{
		// Scrollbar
		if (content_direction = e_scroll.VERTICAL)
			scrollbar_draw(tab.scroll, e_scroll.VERTICAL, content_x + dividew, content_y, content_height, maxh + (tab.script ? 20 : 32))
		else
			scrollbar_draw(tab.scroll, e_scroll.HORIZONTAL, content_x, content_y + content_height - 35, content_width, dx + dw - content_x + tab.scroll.value + 15)
	}
}


function panel_draw_inspector_summary(catamount)
{
    tab_control(58)
    draw_control_surface(dx, dy, dw, 54, c_level_top, c_border, a_border, 1, 6)
    draw_button_surface(dx + 4, dy + 7, 3, 40, timeline_track_accent(tl_edit), 1, 1)
    var name = tl_edit_amount > 1 ? string(tl_edit_amount) + " objects selected" : string_remove_newline(tl_edit.display_name);
    var status = tl_edit_amount > 1 ? "Multiple selection" : string_remove_newline(tl_edit.type_name);
    if (tl_edit_amount = 1)
        status += tl_edit.lock ? " · Locked" : (tl_edit.animated ? " · Animated" : " · Static")
    var reserved = dw >= 200 ? 64 : 12;
    draw_set_font(font_value)
    draw_label(string_limit(name, max(1, dw - reserved - 18)), dx + 12, dy + 17, fa_left, fa_middle, c_text_main, 1, font_value)
    draw_set_font(font_caption)
    draw_label(string_limit(status, max(1, dw - reserved - 18)), dx + 12, dy + 36, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
    if (dw >= 200)
    {
        var bx = dx + dw - 58;
        var expand = draw_button_icon("inspector/expand/" + string(tab), bx, dy + 15, 24, 24, false, icons.CHEVRON_DOWN_TINY, null, catamount = 0, "");
        var collapse = draw_button_icon("inspector/collapse/" + string(tab), bx + 28, dy + 15, 24, 24, false, icons.CHEVRON_UP_TINY, null, catamount = 0, "");
        if (content_mouseon && app_mouse_box(bx, dy + 15, 24, 24, "place"))
            tip_set("Expand all inspector sections", bx, dy + 15, 24, 24)
        if (content_mouseon && app_mouse_box(bx + 28, dy + 15, 24, 24, "place"))
            tip_set("Collapse all inspector sections", bx + 28, dy + 15, 24, 24)
        if (expand || collapse)
            for (var i = 0; i < tab.category_amount; i++)
                if (tab.category[i].enabled) tab.category[i].show = expand;
    }
    tab_next()
}

