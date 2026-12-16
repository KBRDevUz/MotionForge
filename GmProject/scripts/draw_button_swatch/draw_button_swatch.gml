/// @arg x
/// @arg y
/// @arg width
/// @arg height
/// @arg name
/// @arg color

function draw_button_swatch(xx, yy, wid, hei, name, color)
{
	if (xx + wid < content_x || xx > content_x + content_width || yy + hei < content_y || yy > content_y + content_height)
		return 0
	
	var mouseon, mouseclick;
	mouseon = app_mouse_box(xx, yy, wid, hei) && content_mouseon
	mouseclick = mouseon && mouse_left
	
	if (mouseon)
		mouse_cursor = cr_handpoint
	
	microani_set(name, null, mouseon, mouseclick, false)
	microani_update(mouseon, mouseclick, false)
	
	tip_set(text_get(name), xx, yy, wid, hei)
	
	draw_control_surface(xx, yy, wid, hei, color, c_black, .15, 1, 4)
	
	// Hover/press animation
	var buttoncolor, buttonalpha;
	buttoncolor = merge_color(c_white, c_black, microani_arr[e_microani.PRESS])
	buttonalpha = lerp(0, .17, microani_arr[e_microani.HOVER] * (1 - microani_arr[e_microani.PRESS]))
	buttonalpha = lerp(buttonalpha, .20, microani_arr[e_microani.PRESS])
	
	draw_button_surface(xx, yy, wid, hei, buttoncolor, buttonalpha, 4)
	draw_box_hover(xx, yy, wid, hei, microani_arr[e_microani.HOVER])
	
	if (mouseon && mouse_left_released)
		return true
}
