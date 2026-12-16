/// @arg name
/// @arg x
/// @arg y
/// @arg [width]
/// @arg [icon]
/// @arg [type]
/// @arg [script]
/// @arg [anchor]
/// @arg [disabled]

function draw_button_label(name, xx, yy, wid = null, icon = null, type = e_button.NORMAL, script = null, anchor = e_anchor.LEFT, disabled = false, padding = button_padding_x, literal = null)
{
	var font, cap, contentwid, hei;
	cap = literal == null ? text_get(name) : literal
	
	if (type = e_button.FILLED_BIG || type = e_button.NORMAL_BIG)
	{
		hei = 48
		font = font_button
	}
	else if (type = e_button.TOOLBAR)
	{
		hei = toolbar_size
		font = font_value
	}
	else if (type = e_button.IMPORT_SELECTION)
	{
		hei = 64
		font = font_heading_big
	}
	else
	{
		hei = 34
		font = font_button
	}
	
	// Calculate width/position
	draw_set_font(font)
	contentwid = literal == null ? button_label_width(name, icon, 0, font) : string_width(cap) + (icon != null ? 32 : 0)
	
	if (wid = null)
		wid = contentwid + padding * 2
	
	if (contentwid + padding * 2 > wid || literal != null)
	{
		cap = string_limit(cap, max(0, wid - padding * 2 - (icon != null ? 32 : 0)))
		contentwid = string_width(cap) + (icon != null ? 32 : 0)
		if (cap = "" && icon != null) contentwid = min(wid, 24)
	}

	if (anchor = e_anchor.CENTER)
		xx = xx - floor(wid/2)
	else if (anchor = e_anchor.RIGHT)
		xx -= wid
	
	if (yy > content_y + content_height || yy + hei < content_y || xx > content_x + content_width || xx + wid < content_x)
		return 0
	
	var mouseon, mouseclick;
	
	mouseon = app_mouse_box(xx, yy, wid, hei) && content_mouseon && !disabled
	mouseclick = mouseon && mouse_left
	microani_set(name, script, mouseon, mouseclick, false)
	
	if (mouseon)
		mouse_cursor = cr_handpoint
	
	var focus, backcolor, backalpha, linecolor, linealpha, contentcolor, contentalpha, contentx;
	focus = max(microani_arr[e_microani.ACTIVE], microani_arr[e_microani.PRESS])
	
	if (type = e_button.FILLED || type = e_button.FILLED_BIG || type = e_button.IMPORT_SELECTION)
	{
		backcolor = merge_color(c_accent, c_accent_hover, microani_arr[e_microani.HOVER])
		backcolor = merge_color(backcolor, c_accent_pressed, focus)
		backcolor = merge_color(backcolor, c_text_tertiary, microani_arr[e_microani.DISABLED])
		backalpha = lerp(1, a_text_tertiary, microani_arr[e_microani.DISABLED])
		
		contentcolor = c_button_text
		contentalpha = a_button_text
	}
	else
	{
		backcolor = merge_color(c_overlay, c_accent_overlay, focus)
		backalpha = lerp(0, a_overlay, microani_arr[e_microani.HOVER])
		backalpha = lerp(backalpha, a_accent_overlay, focus)
		backalpha = lerp(backalpha, 0, microani_arr[e_microani.DISABLED])
		
		contentcolor = merge_color(c_text_secondary, c_text_main, microani_arr[e_microani.HOVER])
		contentcolor = merge_color(contentcolor, c_accent, focus)
		contentcolor = merge_color(contentcolor, c_text_tertiary, microani_arr[e_microani.DISABLED])
		contentalpha = lerp(a_text_secondary, a_text_main, microani_arr[e_microani.HOVER])
		contentalpha = lerp(contentalpha, 1, focus)
		contentalpha = lerp(contentalpha, a_text_tertiary, microani_arr[e_microani.DISABLED])
		
		linecolor = merge_color(c_border, c_accent, focus)
		linealpha = lerp(a_border, a_accent, focus)
	}
	
	// Draw the base before the interaction overlay so hover and press remain visible.
	if (type = e_button.NORMAL || type = e_button.NORMAL_BIG)
	{
		draw_button_surface(xx, yy, wid, hei, linecolor, linealpha)
		draw_button_surface(xx + 1, yy + 1, wid - 2, hei - 2, c_level_top, 1)
		draw_button_surface(xx + 1, yy + 1, wid - 2, hei - 2, backcolor, backalpha)
	}
	else if (type = e_button.TOOLBAR)
		draw_button_surface(xx + 2, yy + 3, wid - 4, hei - 6, backcolor, backalpha)
	else
		draw_button_surface(xx, yy, wid, hei, backcolor, backalpha)

	// Focus ring
	draw_box_hover(xx, yy, wid, hei, microani_arr[e_microani.PRESS])
	
	contentx = floor(xx + (wid - contentwid) / 2)
	
	// Draw icon
	if (icon != null)
	{
		draw_image(spr_icons, icon, cap = "" ? xx + wid / 2 : contentx + 12, yy + hei/2, 1, 1, contentcolor, contentalpha)
		contentx += 32
	}
	
	// Draw label
	draw_label(cap, contentx, yy + hei/2, fa_left, fa_middle, contentcolor, contentalpha)
	
	microani_update(mouseon, mouseclick, false, disabled)
	if (mouseon && cap != (literal == null ? text_get(name) : literal))
		tip_set(literal == null ? text_get(name) : literal, xx, yy, wid, hei)
	
	if (mouseon && mouse_left_released)
	{
		if (script != null)
			script_execute(script)
		
		return true
	}
}

/// Native rounded surface; radius is clamped for narrow or animated controls.
function draw_button_surface(xx, yy, wid, hei, color, alpha, radius = 5)
{
	if (wid <= 0 || hei <= 0 || alpha <= 0) return 0
	var r = min(max(0, radius), floor(wid / 2), floor(hei / 2));
	if (r < 2)
	{
		draw_box(xx, yy, wid, hei, false, color, alpha)
		return 0;
	}
	alpha *= draw_get_alpha()
	var k = r * 0.293;
	var m = r * 0.134;
	draw_primitive_begin(pr_trianglefan)
	draw_vertex_color(xx + wid / 2, yy + hei / 2, color, alpha)
	draw_vertex_color(xx + r, yy, color, alpha)
	draw_vertex_color(xx + wid - r, yy, color, alpha)
	draw_vertex_color(xx + wid - r + r * 0.5, yy + m, color, alpha)
	draw_vertex_color(xx + wid - k, yy + k, color, alpha)
	draw_vertex_color(xx + wid - m, yy + r * 0.5, color, alpha)
	draw_vertex_color(xx + wid, yy + r, color, alpha)
	draw_vertex_color(xx + wid, yy + hei - r, color, alpha)
	draw_vertex_color(xx + wid - m, yy + hei - r * 0.5, color, alpha)
	draw_vertex_color(xx + wid - k, yy + hei - k, color, alpha)
	draw_vertex_color(xx + wid - r * 0.5, yy + hei - m, color, alpha)
	draw_vertex_color(xx + wid - r, yy + hei, color, alpha)
	draw_vertex_color(xx + r, yy + hei, color, alpha)
	draw_vertex_color(xx + r * 0.5, yy + hei - m, color, alpha)
	draw_vertex_color(xx + k, yy + hei - k, color, alpha)
	draw_vertex_color(xx + m, yy + hei - r * 0.5, color, alpha)
	draw_vertex_color(xx, yy + hei - r, color, alpha)
	draw_vertex_color(xx, yy + r, color, alpha)
	draw_vertex_color(xx + m, yy + r * 0.5, color, alpha)
	draw_vertex_color(xx + k, yy + k, color, alpha)
	draw_vertex_color(xx + r * 0.5, yy + m, color, alpha)
	draw_vertex_color(xx + r, yy, color, alpha)
	draw_primitive_end()
}

/// Shared bordered inputs, cards and popup surfaces.
function draw_control_surface(xx, yy, wid, hei, fill, edge, edgealpha = 1, fillalpha = 1, radius = 5)
{
	if (wid <= 0 || hei <= 0) return 0
	draw_button_surface(xx, yy, wid, hei, edge, edgealpha, radius)
	draw_button_surface(xx + 1, yy + 1, wid - 2, hei - 2, fill, fillalpha, max(0, radius - 1))
}

// Action strips share the same 28px grid in all inspectors. Wrap instead of hiding buttons.
function draw_action_grid_layout(wid, count)
{
    var columns = max(1, min(count, floor(max(0, wid - 8) / 28)));
    var rows = max(1, ceil(count / columns));
    return [columns, rows * 28 + 8];
}

function draw_action_grid_position(xx, yy, layout, slot)
{
    return [xx + 6 + (slot mod layout[0]) * 28, yy + 6 + floor(slot / layout[0]) * 28];
}

function draw_action_grid_surface(xx, yy, wid, layout)
{
    draw_control_surface(xx, yy, wid, layout[1], c_level_bottom, c_border, a_border, 1, 6)
}
