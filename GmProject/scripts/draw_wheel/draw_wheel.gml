/// @arg name
/// @arg x
/// @arg y
/// @arg color
/// @arg value
/// @arg min
/// @arg max
/// @arg default
/// @arg snap
/// @arg textbox
/// @arg script
/// @arg [radius]
/// @arg [sprite]

function draw_wheel(name, xx, yy, color, value, minval, maxval, def, snapval, tbx, script, rad = 24, spr = null)
{
	if (xx + rad < content_x || xx - rad > content_x + content_width || yy + rad < content_y || yy - rad > content_y + content_height)
		return 0
	
	// A full-size dial with tick marks, a colored arc and a readable value.
	context_menu_area(xx - rad, yy - rad, rad * 2, rad * 2, "context_menu/value", value, e_context_type.NUMBER, script, def)
	var hovered = app_mouse_box(xx - rad, yy - rad, rad * 2, rad * 2) && content_mouseon;
	draw_radial_track(xx, yy, rad - 1, color, value, hovered || window_busy = name)
	draw_set_font(font_digits)
	var label = string_decimals(value) + tbx.suffix;
	draw_label(string_limit(label, rad * 2 - 12), xx, yy, fa_center, fa_middle, c_text_main, 1, font_digits)
	
	// Dragging
	if (window_busy = name)
	{
		mouse_cursor = cr_handpoint
		
		var angle1, angle2, newval;
		angle1 = point_direction(xx, yy, mouse_x, mouse_y)
		angle2 = point_direction(xx, yy, mouse_previous_x, mouse_previous_y)
		wheel_drag_value += angle_difference_fix(angle1, angle2) * dragger_multiplier
		
		if (app.setting_unlimited_values)
			newval = snap(wheel_drag_value, snapval)
		else
			newval = clamp(snap(wheel_drag_value, snapval), minval, maxval)
		
		script_execute(script, newval - value, true)
		
		if (!mouse_left)
		{
			window_busy = ""
			app_mouse_clear()
		}
	}
	
	// Wheel click
	if (hovered)
	{
		mouse_cursor = cr_handpoint
		
		if (mouse_left_pressed) // Start dragging
		{
			var newval = clamp(snap(value + angle_difference_fix(point_direction(xx, yy, mouse_x, mouse_y), value), snapval), minval, maxval);
			script_execute(script, newval - value, true)
			window_focus = name
			window_busy = name
			wheel_drag_value = newval
		}
	}
}


// Shared round degree control. Keep the input's zero angle and wrap behavior.
function draw_radial_track(xx, yy, rad, color, value, active)
{
	draw_circle_ext(xx, yy, rad, false, 48, c_border, a_border)
	draw_circle_ext(xx, yy, rad - 1, false, 48, c_input_background, 1)
	for (var tick = 0; tick < 12; tick++)
	{
		var angle = tick * 30;
		draw_line_ext(xx + lengthdir_x(rad - 3, angle), yy + lengthdir_y(rad - 3, angle), xx + lengthdir_x(rad - 6, angle), yy + lengthdir_y(rad - 6, angle), c_text_tertiary, a_text_tertiary)
	}
	var progress = mod_fix(value, 360);
	for (var angle = 0; angle < progress; angle += 8)
	{
		var nextangle = min(progress, angle + 8);
		draw_line_ext(xx + lengthdir_x(rad - 2, angle), yy + lengthdir_y(rad - 2, angle), xx + lengthdir_x(rad - 2, nextangle), yy + lengthdir_y(rad - 2, nextangle), color, 1)
	}
	draw_circle_ext(xx + lengthdir_x(rad - 3, value), yy + lengthdir_y(rad - 3, value), active ? 5 : 4, false, 20, color, 1)
}
