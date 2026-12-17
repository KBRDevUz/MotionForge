function tab_frame_editor_buttons(title)
{
	var bx, by, alpha;
    var linked = context_menu_group_temp = e_context_group.SCALE;
    var slider = context_menu_group_temp = e_context_group.BEND && setting_advanced_mode;
    var zero = (context_menu_group_temp = e_context_group.POSITION || context_menu_group_temp = e_context_group.ROTATION) &&
        (tl_edit.type != e_tl_type.MODEL_PART || tl_edit.part_of = null) && tl_edit.type != e_tl_type.PATH_POINT;
    var count = 3 + (linked || slider || zero);
    var layout = inspector_transform_layout(dw, count);
    var columns = layout[0], narrow = layout[1], rows = layout[2];
    var slot = 0;
    draw_set_font(font_label)
    draw_label(string_limit(text_get(title), max(1, dw - (narrow ? 0 : count * 28 + 4))), dx, dy + 12,
        fa_left, fa_middle, c_text_secondary, a_text_secondary, font_label)
    bx = dx + dw - 24
    by = dy + (narrow ? 26 : 0)
    var starty = by;
    if (narrow)
        draw_control_surface(dx, by - 1, dw, rows * 28, c_level_top, c_border, a_border * .5, 1, 5)
	
	if (context_menu_name = "")
		context_menu_group = context_menu_group_temp
	
	content_name = "buttons" + string(context_menu_group_temp)
	alpha = lerp(.68, 1, microani_arr[e_microani.HOVER])
	
	draw_set_alpha(alpha)
	
	if (context_menu_group_temp = e_context_group.SCALE)
	{
		if (frame_editor.transform.scale_all)
			draw_set_alpha(1)
		
		draw_button_icon(content_name + "link", bx, by, 24, 24, frame_editor.transform.scale_all, icons.LINK, action_group_combine_scale, false, frame_editor.transform.scale_all ? "context_menu/scale_separate" : "context_menu/scale_combine")
		slot++
        bx = dx + dw - 24 - (slot mod columns) * 28
        by = starty + (slot div columns) * 28
		
		draw_set_alpha(alpha)
	}
	
	if (context_menu_group_temp = e_context_group.BEND && setting_advanced_mode)
	{
		if (frame_editor.transform.bend_sliders)
			draw_set_alpha(1)
		
		draw_button_icon(content_name + "sliders", bx, by, 24, 24, frame_editor.transform.bend_sliders, icons.SLIDERS, action_group_bend_sliders, false, frame_editor.transform.bend_sliders ? "context_menu/bend_wheels" : "context_menu/bend_sliders")
		slot++
        bx = dx + dw - 24 - (slot mod columns) * 28
        by = starty + (slot div columns) * 28
		
		draw_set_alpha(alpha)
	}
	
	if ((context_menu_group_temp = e_context_group.POSITION || context_menu_group_temp = e_context_group.ROTATION) &&
		(tl_edit.type != e_tl_type.MODEL_PART || tl_edit.part_of = null) && tl_edit.type != e_tl_type.PATH_POINT)
	{
		if (draw_button_icon(content_name + "reset_zero", bx, by, 24, 24, false, icons.RESET_ZERO, null, false, "context_menu/group/reset_zero"))
		{
			if (context_menu_group_temp = e_context_group.POSITION)
				action_tl_frame_pos_xyz(point3D(0))
			else
				action_tl_frame_rot_xyz(vec3(0))
		}

		slot++
        bx = dx + dw - 24 - (slot mod columns) * 28
        by = starty + (slot div columns) * 28
	}

	draw_button_icon(content_name + "reset", bx, by, 24, 24, false, icons.RESET, action_group_reset, false, "context_menu/group/reset")
	slot++
        bx = dx + dw - 24 - (slot mod columns) * 28
        by = starty + (slot div columns) * 28
	
	draw_button_icon(content_name + "paste", bx, by, 24, 24, false, icons.PASTE, action_group_paste, context_group_copy_list[|context_menu_group] = null, "context_menu/group/paste")
	slot++
        bx = dx + dw - 24 - (slot mod columns) * 28
        by = starty + (slot div columns) * 28
	
	draw_button_icon(content_name + "copy", bx, by, 24, 24, false, icons.COPY, action_group_copy, false, "context_menu/group/copy")
	slot++
        bx = dx + dw - 24 - (slot mod columns) * 28
        by = starty + (slot div columns) * 28
	
	draw_set_alpha(1)
    dy += 26 + (narrow ? rows * 28 + 4 : 0)
}

function inspector_transform_layout(width, count)
{
    var narrow = width < count * 28 + 92;
    var columns = narrow ? max(1, floor(width / 28)) : count;
    return [columns, narrow, ceil(count / columns)]
}
