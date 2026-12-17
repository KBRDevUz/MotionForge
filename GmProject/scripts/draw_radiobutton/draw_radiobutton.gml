/// @arg name
/// @arg x
/// @arg y
/// @arg value
/// @arg active
/// @arg script

function draw_radiobutton(name, xx, yy, value, active, script)
{
	var text, w, h, pressed;
	text = text_get(name)
	
	draw_set_font(font_label)
	
	w = 28 + string_width(text)
	h = ui_small_height
	
	// Mouse
	var mouseon, mouseclick;
	mouseon = app_mouse_box(xx, yy, w, h) && content_mouseon && (window_busy = "")
	mouseclick = mouseon && mouse_left
	
	pressed = false
	
	if (mouseon)
	{
		if (mouse_left || mouse_left_released)
			pressed = true
		
		mouse_cursor = cr_handpoint
	}
	
	// Set micro animation before drawing
	microani_set(name, script, mouseon, mouseclick, active)
	
	var buttonx, buttony;
	buttonx = xx + 10
	buttony = (yy + (ui_small_height/2))
	
	// Draw button
	var buttoncolor = merge_color(c_text_secondary, c_accent, microani_arr[e_microani.PRESS]);
	buttoncolor = merge_color(buttoncolor, c_accent, microani_arr[e_microani.ACTIVE])
	
	var buttonalpha = lerp(a_text_secondary, 1, microani_arr[e_microani.PRESS]);
	buttonalpha = lerp(buttonalpha, 1, microani_arr[e_microani.ACTIVE])
	
    draw_control_surface(buttonx - 8, buttony - 8, 16, 16, c_input_background, buttoncolor, buttonalpha, 1, 8)
    draw_button_surface(buttonx - 4, buttony - 4, 8, 8, c_accent, microani_arr[e_microani.ACTIVE], 4)
	
	// Draw hover outline
	draw_image(spr_radiobutton_hover, 0, buttonx, buttony, 1, 1, c_accent_hover, a_accent_hover * microani_arr[e_microani.HOVER])
	
	// Label
	draw_label(text, xx + 28, yy + h/2, fa_left, fa_middle, merge_color(c_text_secondary, c_text_main, microani_arr[e_microani.ACTIVE]), lerp(a_text_secondary, a_text_main, microani_arr[e_microani.ACTIVE]), font_value)
	
	microani_update(mouseon, mouseclick, active)
	
	// Press
	if (pressed && mouse_left_released)
	{
		if (script != null)
			script_execute(script, value)
		
		return true
	}
}
