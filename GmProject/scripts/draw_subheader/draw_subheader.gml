/// @arg category
/// @arg x
/// @arg y
/// @arg width
/// @arg height

function draw_subheader(cat, xx, yy, w, h)
{
	var mouseon, cap, iconframe;
	
	draw_set_font(font_subheading)
	cap = string_limit(text_get(cat.name), max(0, w - (app.panel_compact ? 28 : 50)))
	
	mouseon = app_mouse_box(xx, yy, w, h) && content_mouseon
	
	microani_set(cat.name + "close", null, false, false, cat.show, false)
	
	var color, alpha, focus, frame;
	draw_control_surface(xx, yy + 1, w, h - 2, c_level_top, c_border, a_border * .4, 1, 5)
    if (cat.show)
        draw_button_surface(xx + 1, yy + 5, 2, max(1, h - 10), c_accent, a_accent, 1)
	draw_button_surface(xx, yy + 1, w, h - 2, c_overlay, a_overlay * microani_arr[e_microani.HOVER], 5)
	focus = max(microani_arr[e_microani.ACTIVE], microani_arr[e_microani.PRESS])
	
	color = merge_color(c_text_secondary, c_text_main, microani_arr[e_microani.HOVER])
	color = merge_color(color, c_text_main, focus)
	color = merge_color(color, c_accent_hover, microani_arr[e_microani.HOVER] * microani_arr[e_microani.ACTIVE])
	color = merge_color(color, c_accent_pressed, microani_arr[e_microani.PRESS] * microani_arr[e_microani.ACTIVE])
	
	alpha = lerp(a_text_secondary, a_text_main, microani_arr[e_microani.HOVER])
	alpha = lerp(alpha, a_accent, focus)
	
	frame = floor((sprite_get_number(spr_chevron_ani) - 1) * microani_arr[e_microani.ACTIVE])
	
	if (is_array(cat.icon))
		iconframe = (setting_theme.dark ? cat.icon[1] : cat.icon[0])
	else
		iconframe = cat.icon
	
	draw_image(spr_chevron_ani, frame, xx + w - 11, yy + h/2, 1, 1, color, alpha)
	
	if (app.panel_compact)
		draw_label(cap, xx + 4, yy + h/2, fa_left, fa_middle, color, alpha)
	else
	{
		draw_image(spr_icons, iconframe, xx + 12, yy + h/2, 1, 1, color, alpha)
		draw_label(cap, xx + 26, yy + h/2, fa_left, fa_middle, color, alpha)
	}
	
	microani_update(mouseon, (mouseon && mouse_left), cat.show)
	
	if (mouseon)
	{
		mouse_cursor = cr_handpoint
		
		if (mouse_left_released)
			cat.show = !cat.show
	}
}

// Non-collapsible section heading for render and property groups.
function draw_section_heading(name, xx, yy, w, h)
{
    draw_button_surface(xx, yy + 1, w, h - 2, c_level_top, 1, 5)
    draw_set_font(font_subheading)
    draw_label(string_limit(text_get(name), max(0, w - 16)), xx + 8, yy + h / 2, fa_left, fa_middle, c_text_main, a_text_main)
}
