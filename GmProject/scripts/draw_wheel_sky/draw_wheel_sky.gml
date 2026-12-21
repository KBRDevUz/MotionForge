/// @arg name
/// @arg x
/// @arg y
/// @arg value
/// @arg default
/// @arg script
/// @arg textbox
/// @arg time

function draw_wheel_sky(name, xx, yy, value, def, script, tbx, time, radius = 44)
{
	var rad, sunx, suny, moonx, moony, mouseon, sunmouseon, moonmouseon;
	
	if (textbox_jump)
		ds_list_add(textbox_list, [ tbx, content_tab, yy, content_y, content_height ])
	
	rad = clamp(radius, 24, 44)
	if (xx + rad < content_x || xx - rad > content_x + content_width || yy + rad < content_y || yy - rad > content_y + content_height)
		return 0
	
	mouseon = app_mouse_box(xx - rad, yy - rad, rad*2, rad*2) && content_mouseon
	
	context_menu_area(xx - (rad + 10), yy - (rad + 10), (rad + 10) * 2, (rad + 10) * 2, "context_menu/value", value, time ? e_context_type.TIME : e_context_type.NUMBER, script, def)
	
	// Use "Pressing" & "Disabled" states for animations with sun/moon
	microani_set(name, script, mouseon, (window_busy = name && !wheel_drag_moon), (window_focus = string(tbx)), (window_busy = name && wheel_drag_moon))
	
	var active, color, alpha;
	active = min(1, microani_arr[e_microani.PRESS] + microani_arr[e_microani.ACTIVE] + microani_arr[e_microani.DISABLED])
	
	var woffset = time ? 0 : -90;
	
	// Outline
	color = merge_color(c_text_tertiary, c_text_secondary, min(1, microani_arr[e_microani.HOVER] + active))
	alpha = lerp(a_text_tertiary, a_text_secondary, min(1, microani_arr[e_microani.HOVER] + active))
	draw_radial_track(xx, yy, rad, c_accent, value + 90 + woffset, active > 0 || mouseon)
	// The upper half of the time dial is daylight, the lower half is night.
	if (time)
	{
		for (var tick = 0; tick < 360; tick += 6)
		{
			var markcolor = tick < 180 ? c_control_yellow : c_axisblue;
			draw_line_ext(xx + lengthdir_x(rad - 8, tick), yy + lengthdir_y(rad - 8, tick), xx + lengthdir_x(rad - 8, tick + 6), yy + lengthdir_y(rad - 8, tick + 6), markcolor, .8)
		}
	}
	
	// Label
	color = merge_color(c_text_secondary, c_text_main, microani_arr[e_microani.HOVER])
	color = merge_color(color, c_accent, active)
	alpha = lerp(a_text_secondary, a_text_main, microani_arr[e_microani.HOVER])
	alpha = lerp(alpha, 1, active)
	draw_set_font(font_label)
	draw_label(string_limit(text_get(name), rad * 2 - 20), xx, yy - 4, fa_center, fa_bottom, color, alpha, font_label)
	
	// Sun
	color = merge_color(c_text_secondary, c_text_main, microani_arr[e_microani.PRESS])
	color = merge_color(color, c_accent, microani_arr[e_microani.PRESS])
	alpha = lerp(a_text_secondary, a_text_main, microani_arr[e_microani.PRESS])
	alpha = lerp(alpha, 1, microani_arr[e_microani.PRESS])
	sunx = floor(xx + lengthdir_x(rad, value + 90 + woffset))
	suny = floor(yy + lengthdir_y(rad, value + 90 + woffset))
	sunmouseon = (app_mouse_box(sunx - 12, suny - 12, 24, 24) && content_mouseon)
	draw_circle_ext(sunx, suny, 12, false, 32, c_input_background, 1)
	draw_circle_ext(sunx, suny, 12, true, 32, time ? c_control_yellow : c_accent, 1)
	draw_image(spr_icons, time ? icons.SUN : icons.ROTATE, sunx, suny, 1, 1, time ? c_control_yellow : c_accent, 1)
	
	// Moon
	color = merge_color(c_text_secondary, c_text_main, microani_arr[e_microani.DISABLED])
	color = merge_color(color, c_accent, microani_arr[e_microani.DISABLED])
	alpha = lerp(a_text_secondary, a_text_main, microani_arr[e_microani.DISABLED])
	alpha = lerp(alpha, 1, microani_arr[e_microani.DISABLED])
	moonx = floor(xx + lengthdir_x(rad, value - 90 + woffset))
	moony = floor(yy + lengthdir_y(rad, value - 90 + woffset))
	moonmouseon = time && app_mouse_box(moonx - 12, moony - 12, 24, 24) && content_mouseon
	if (time)
	{
		draw_circle_ext(moonx, moony, 12, false, 32, c_input_background, 1)
		draw_circle_ext(moonx, moony, 12, true, 32, c_axisblue, 1)
		draw_image(spr_icons, icons.MOON, moonx, moony, 1, 1, c_axisblue, 1)
	}
	
	microani_update(mouseon || sunmouseon || moonmouseon, (window_busy = name && !wheel_drag_moon), (window_focus = string(tbx)), (window_busy = name && wheel_drag_moon))
	
	// Click
	if (sunmouseon || moonmouseon || (mouseon && point_distance(xx, yy, mouse_x, mouse_y) >= rad - 14))
	{
		mouse_cursor = cr_handpoint
		
		if (mouse_left_pressed) // Start dragging
		{
			window_focus = name
			window_busy = name
			wheel_drag_moon = moonmouseon // Drag moon?
			
			if (!wheel_drag_moon)
			{
				var add = angle_difference_fix(point_direction(xx, yy, mouse_x, mouse_y) - 90, value + woffset);
				script_execute(script, add, true)
			}
		}
	}
	
	// Dragging
	if (window_busy = name && !mouse_left_pressed)
	{
		var angle1, angle2, add;
		mouse_cursor = cr_handpoint
		angle1 = point_direction(xx, yy, mouse_x, mouse_y) - 90
		angle2 = point_direction(xx, yy, mouse_previous_x, mouse_previous_y) - 90
		add = angle_difference_fix(angle1, angle2)
		script_execute(script, add, true)
		
		if (!mouse_left)
		{
			window_busy = ""
			app_mouse_clear()
		}
	}
	
	// Textbox
	draw_set_font(font_value)
	
	var label, labelw, labelx;
	if (time)
		label = (window_focus = string(tbx) ? tbx.text : rotation_get_time(value))
	else
		label = (window_focus = string(tbx) ? tbx.text : (string(value) + tbx.suffix))
	
	labelw = min(rad * 2 - 22, max(38, string_width(label) + 10))
	labelx = xx - labelw/2
	draw_control_surface(labelx - 2, yy + 2, labelw + 4, 20, c_level_top, window_focus = string(tbx) ? c_accent : c_border, 1, 1, 6)
	
	if (window_focus = string(tbx))
	{
		if (textbox_draw(tbx, labelx, yy + 4, labelw, 18))
		{
			if (time)
				script_execute(script, time_get_rotation(tbx.text), false)
			else
				script_execute(script, clamp(string_get_real(tbx.text, 0), -no_limit, no_limit), false)
		}
	}
	else
		draw_label(string_limit(label, labelw), xx, yy + 12, fa_center, fa_middle, c_text_main, a_text_main, font_value)
	
	// Textbox click
	if (app_mouse_box(labelx, yy + 4, labelw, 16) && content_mouseon)
	{
		mouse_cursor = cr_handpoint
		
		if (mouse_left_pressed)
		{
			if (time)
				tbx.text = rotation_get_time(value)
			else
				tbx.text = string(value)
			
			window_focus = string(tbx)
		}
	}
}
