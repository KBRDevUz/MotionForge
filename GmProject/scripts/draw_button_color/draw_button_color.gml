/// @arg name
/// @arg x
/// @arg y
/// @arg width
/// @arg color
/// @arg default
/// @arg hsvmode
/// @arg script
/// @arg [samerow]

function draw_button_color(name, xx, yy, w, color, def, hsvmode, script, samerow = false)
{
	var textx, textw, buttonx, buttonw, mini, h, mouseon, mouseclick, active, click;
	textx = xx
	mini = (w < 32)
	h = (mini ? 24 : ui_small_height)
	
	if (mini)
	{
		buttonx = xx
		buttonw = w
	}
	else if (!samerow && !app.panel_compact && tab_columns_count > 1)
	{
		buttonx = xx
		buttonw = w
		textw = w
		
		yy += (label_height + 8)
	}
	else
	{
		buttonx = xx + floor(w/2)
		buttonw = floor(w/2)
		textw = floor(w/2) - 8
	}
	
	active = (settings_menu_name = "colorpicker" && colorpicker.value_name = name && colorpicker.camera_effect_edit_type = camera_effect_type_edit)
	mouseon = app_mouse_box(buttonx, yy, buttonw, h) && content_mouseon
	mouseclick = mouseon && mouse_left
	
	if (mouseon)
		mouse_cursor = cr_handpoint
	
	click = context_menu_area(xx, yy, w, h, "context_menu/value", color, e_context_type.COLOR, script, def)
	microani_set(name, script, mouseon, mouseclick, active, false, 1, true)
	
	// Draw button
	var col, alpha, labelcolor, labelalpha;
	
	// Fill
	col = merge_color(0, c_overlay, microani_arr[e_microani.HOVER])
	col = merge_color(col, c_accent_overlay, microani_arr[e_microani.ACTIVE])
	alpha = lerp(0, a_overlay, microani_arr[e_microani.HOVER])
	alpha = lerp(alpha, a_accent_overlay, microani_arr[e_microani.ACTIVE])
	var fillcol = col, fillalpha = alpha;
	
	// Fill border
	col = merge_color(c_border, c_text_tertiary, microani_arr[e_microani.HOVER])
	col = merge_color(col, c_accent, microani_arr[e_microani.ACTIVE])
	alpha = lerp(a_border, a_text_tertiary, microani_arr[e_microani.HOVER])
	alpha = lerp(alpha, a_accent, microani_arr[e_microani.ACTIVE])
	draw_control_surface(buttonx, yy, buttonw, h, c_level_top, col, alpha)
	draw_button_surface(buttonx + 1, yy + 1, buttonw - 2, h - 2, fillcol, fillalpha, 4)
	
	// Color
	draw_control_surface(buttonx + 3, yy + 3, buttonw - 6, h - 6, color, c_border, a_border, 1, 4)
	
	// Hover
	draw_box_hover(buttonx, yy, buttonw, h, microani_arr[e_microani.PRESS])
	
	if (!mini)
	{
		// Label
		labelcolor = merge_color(c_text_secondary, c_text_main, microani_arr[e_microani.HOVER])
		labelcolor = merge_color(labelcolor, c_accent, microani_arr[e_microani.ACTIVE])
		labelcolor = merge_color(labelcolor, c_text_tertiary, microani_arr[e_microani.DISABLED])
	
		labelalpha = lerp(a_text_secondary, a_text_main, microani_arr[e_microani.HOVER])
		labelalpha = lerp(labelalpha, a_accent, microani_arr[e_microani.ACTIVE])
		labelalpha = lerp(labelalpha, a_text_tertiary, microani_arr[e_microani.DISABLED])
		
		draw_set_font(font_label)
		
		if (!samerow && !app.panel_compact && tab_columns_count > 1)
			draw_label(string_limit(text_get(name), textw - 8), xx, yy - (label_height + 8), fa_left, fa_top, labelcolor, labelalpha)
		else
			draw_label(string_limit(text_get(name), textw - 8), xx, yy + h/2, fa_left, fa_center, labelcolor, labelalpha)
	}
	
	microani_update(mouseon, mouseclick, active || (mouseon && mouse_left), false, true)
	
	if (mouseon && mouse_left_released)
	{
		click = true
		colorpicker_show(name, color, def, script, buttonx, yy, w, h)
		
		if (hsvmode)
			colorpicker.mode = "hsv"
	}
	
	return click
}
