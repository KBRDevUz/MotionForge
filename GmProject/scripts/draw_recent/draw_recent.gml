/// @arg x
/// @arg y
/// @arg width
/// @arg height
/// @arg [mode]

function draw_recent(xx, yy, wid, hei, mode = "")
{
	if (mode = "")
		mode = recent_display_mode
	
	var recenty, mouseon;
	recenty = yy
	
	switch (mode)
	{
		case "simple":
		{
			draw_set_font(font_value)
		
			for (var i = 0; i < recent_list_amount_display; i++)
			{
				var hover = app_mouse_box(xx, recenty, wid, 44) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon;
				mouseon = hover
				var item = recent_list_display[|i];
			
				// Icons
				var iconx = xx + wid - 8;
				iconx -= 24
			
				// Remove
				if (hover)
				{
					if (draw_button_icon("recent/delete" + string(item), iconx, recenty + 8, 24, 24, false, icons.DELETE, null, false, "tooltip/remove"))
						action_recent_remove(item)
					mouseon = mouseon && !app_mouse_box(iconx, recenty + 8, 24, 24)
				}
				iconx -= 24
			
				// Name
				draw_label(string_limit(filename_name(item.name), (iconx - xx) - 12), xx + 12, recenty + 22, fa_left, fa_middle, c_text_main, a_text_main)
			
				// Separator
				draw_box(xx + 4, recenty + 43, wid - 8, 1, false, c_overlay, a_overlay)
			
				// Animation
			microani_set("recent" + string(item), null, mouseon, mouseon && mouse_left, false)
			
				draw_button_surface(xx + 2, recenty + 2, wid - 4, 40, c_overlay, a_overlay * microani_arr[e_microani.HOVER], 5)
				draw_box_hover(xx, recenty, wid, 44, microani_arr[e_microani.HOVER])
			
				draw_button_surface(xx + 2, recenty + 2, wid - 4, 40, c_accent_overlay, a_accent_overlay * microani_arr[e_microani.PRESS], 5)
			
				microani_update(mouseon, mouseon && mouse_left, false)
			
				// Load project
				if (mouseon)
				{
					mouse_cursor = cr_handpoint
				
					if (mouse_left_released)
					{
						if (file_exists_lib(item.filename))
						{
							if (action_toolbar_open(item.filename)) window_state = ""
					
							return 0
						}
						else
							error("error/open_project_exists")
					}
				}
			
				recenty += 44
			
				if (recenty + 44 > yy + hei)
					break
			}
			
			break
		}
	
		case "list":
		{
            if (hei < 72) return 0;
			draw_set_font(font_label)
		
			// Set scrollbar
			var liststart = 0;
		
			if ((recent_list_amount_display * 44) > hei - 28)
			{
				window_scroll_focus = string(recent_scrollbar)
			
				scrollbar_draw(recent_scrollbar, e_scroll.VERTICAL, xx + wid - 12, yy + 28, hei - 28, recent_list_amount_display * 44)
				liststart = snap(recent_scrollbar.value / 44, 1)
				wid -= 12
			}
		
			if (hei < 28)
				return 0
		
			var namewidth, timewidth, namex, timex;
			namewidth = (wid - (12 * 3)) / 2
			timewidth = (wid - (12 * 3)) / 2
			namex = xx + 12
			timex = xx + 12 + namewidth + 12
		
			// File name
			draw_label(text_get("recent/name"), namex, recenty + 14, fa_left, fa_middle, c_text_secondary, a_text_secondary)
		
			// Last opened
			draw_label(text_get("recent/last_opened"), timex, recenty + 14, fa_left, fa_middle, c_text_secondary, a_text_secondary)
		
			recenty += 28
		
			// Draw list
			draw_set_font(font_value)
			for (var i = liststart; i < recent_list_amount_display; i++)
			{
				var hover = app_mouse_box(xx, recenty, wid, 44) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon;
				mouseon = hover
			
				var item = recent_list_display[|i];
			
				// Name
				draw_label(string_limit(filename_name(item.name), namewidth), xx + 12, recenty + 22, fa_left, fa_middle, c_text_main, a_text_main)
			
				// Last opened
				draw_label(string_limit(recent_time_string(item.last_opened), timewidth), timex, recenty + 22, fa_left, fa_middle, c_text_secondary, a_text_secondary)
			
				// Icons
				var iconx = xx + wid - 10;
				iconx -= 24
			
				// Remove
				if (hover)
				{
					if (draw_button_icon("recent/delete" + string(item), iconx, recenty + 10, 24, 24, false, icons.DELETE, null, false, "tooltip/remove"))
						action_recent_remove(item)
					mouseon = mouseon && !app_mouse_box(iconx, recenty + 8, 24, 24)
				}
				iconx -= 28
			
				// Oh yeah. Pin it
				if (hover || item.pinned)
				{
					if (draw_button_icon("recent/pin" + string(item), iconx, recenty + 10, 24, 24, item.pinned, icons.PIN, null, false, "tooltip/pin"))
						action_recent_pin(item)
					mouseon = mouseon && !app_mouse_box(iconx, recenty + 8, 24, 24)
				}
			
				// Separator
				draw_box(xx + 4, recenty + 43, wid - 8, 1, false, c_overlay, a_overlay)
			
				// Animation
			microani_set("recent" + string(item), null, mouseon, mouseon && mouse_left, false)
			
				draw_button_surface(xx + 2, recenty + 2, wid - 4, 40, c_overlay, a_overlay * microani_arr[e_microani.HOVER], 5)
				draw_box_hover(xx, recenty, wid, 44, microani_arr[e_microani.HOVER])
			
				draw_button_surface(xx + 2, recenty + 2, wid - 4, 40, c_accent_overlay, a_accent_overlay * microani_arr[e_microani.PRESS], 5)
			
				microani_update(mouseon, mouseon && mouse_left, false)
			
				// Load project
				if (mouseon)
				{
					mouse_cursor = cr_handpoint
				
					if (mouse_left_released)
					{
						if (file_exists_lib(item.filename))
						{
							if (action_toolbar_open(item.filename)) window_state = ""
					
							return 0
						}
						else
							error("error/open_project_exists")
					}
				}
			
				recenty += 44
			
				if (recenty + 44 > yy + hei)
					break
			}
			
			break
		}
		
        case "grid":
        {
            if (wid < 120 || hei < 40) return 0;
            var layout = recent_grid_layout(wid, hei, recent_list_amount_display);
            var columns = layout[0], cardw = layout[1], cardh = layout[2], gap = layout[3], vieww = layout[4];
            var liststart = 0;
            if (layout[5] > hei)
            {
                window_scroll_focus = string(recent_scrollbar)
                scrollbar_draw(recent_scrollbar, e_scroll.VERTICAL, xx + wid - 12, yy, hei, layout[5])
                liststart = clamp(recent_scrollbar.value, 0, max(0, layout[5] - hei))
            }
            var area = app_mouse_box(xx, yy, vieww, hei);
            clip_begin(xx, yy, vieww, hei)
            for (var i = 0; i < recent_list_amount_display; i++)
            {
                var cardx = xx + (i mod columns) * (cardw + gap);
                var cardy = yy + floor(i / columns) * (cardh + gap) - liststart;
                if (cardy + cardh < yy || cardy >= yy + hei) continue;
                var item = recent_list_display[|i];
                var hover = area && app_mouse_box(cardx, cardy, cardw, cardh) && !popup_mouseon && !toast_mouseon && !context_menu_mouseon;
                mouseon = hover
                draw_control_surface(cardx, cardy, cardw, cardh, c_level_top, item.pinned ? c_accent : c_border, item.pinned ? .8 : a_border, 1, 8)
                var imageh = cardh - 54;
                draw_button_surface(cardx + 6, cardy + 6, cardw - 12, imageh - 6, c_level_bottom, 1, 5)
                var thumbnail = item.thumbnail != null ? item.thumbnail : spr_missing_thumbnail;
                var sw = max(1, sprite_get_width(thumbnail)), sh = max(1, sprite_get_height(thumbnail));
                var scale = min((cardw - 12) / sw, (imageh - 6) / sh);
                draw_sprite_ext(thumbnail, 0, cardx + (cardw - sw * scale) / 2, cardy + 6 + (imageh - 6 - sh * scale) / 2, scale, scale, 0, c_white, 1)
                draw_box(cardx + 8, cardy + imageh + 3, cardw - 16, 1, false, c_border, a_border)
                draw_label(string_limit(item.name, cardw - 20), cardx + 10, cardy + imageh + 18, fa_left, fa_middle, c_text_main, 1, font_value)
                draw_label(string_limit(recent_time_string(item.last_opened), cardw - 20), cardx + 10, cardy + cardh - 13, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
                if (hover || item.pinned)
                {
                    var iconw = hover ? 58 : 30;
                    var iconx = cardx + cardw - iconw - 9;
                    draw_control_surface(iconx, cardy + 9, iconw, 30, c_level_middle, c_border, a_border, .95, 6)
                    mouseon = mouseon && !app_mouse_box(iconx, cardy + 9, iconw, 30)
                    if (hover)
                        if (draw_button_icon("recent/delete" + string(item), iconx + 3, cardy + 12, 24, 24, false, icons.DELETE, null, false, "tooltip/remove"))
                            action_recent_remove(item)
                    if (draw_button_icon("recent/pin" + string(item), iconx + iconw - 27, cardy + 12, 24, 24, item.pinned, icons.PIN, null, false, "tooltip/pin"))
                        action_recent_pin(item)
                }
                if (mouseon)
                {
                    mouse_cursor = cr_handpoint
                    if (mouse_left_released)
                    {
                        clip_end()
                        if (file_exists_lib(item.filename))
                        {
                            if (action_toolbar_open(item.filename)) window_state = "";
                        }
                        else error("error/open_project_exists")
                        return 0
                    }
                }
            }
            clip_end()
            break
        }
	}
	
	// Update list if anything has changed
	if (recent_list_update)
	{
		recent_update()
		recent_list_update = false
	}
}


// Compact card grid with actual scroll width reserved before computing columns.
function recent_grid_layout(wid, hei, count)
{
    var gap = 12, preferred = 180, cardh = 174;
    var columns = max(1, floor((wid + gap) / (preferred + gap)));
    var total = max(0, ceil(count / columns) * (cardh + gap) - gap);
    var vieww = max(0, wid - (total > hei ? 16 : 0));
    columns = max(1, floor((vieww + gap) / (preferred + gap)))
    var cardw = min(230, max(1, floor((vieww - (columns - 1) * gap) / columns)));
    total = max(0, ceil(count / columns) * (cardh + gap) - gap)
    return [columns, cardw, cardh, gap, vieww, total]
}
