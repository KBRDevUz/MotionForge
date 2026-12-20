function tab_frame_editor_bend()
{
	if (tl_edit.model_part = null || tl_edit.model_part.bend_part = null || !tl_edit.value_type[e_value_type.TRANSFORM_BEND])
		return 0
	
	tab_control(26)
	draw_label_value(dx, dy, dw, 24, "Bend handle size", string(round(setting_bend_gizmo_size * 100)) + "%")
	tab_next()
	tab_control(32)
	var width = floor((dw - 8) / 3);
	if (draw_button_label("bend/size/down", dx, dy, width, null, e_button.NORMAL, null, e_anchor.LEFT, setting_bend_gizmo_size <= .5, 4, "−"))
		action_bend_gizmo_size(-.25, true)
	if (draw_button_label("bend/size/reset", dx + width + 4, dy, width, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 4, "100%"))
		action_bend_gizmo_size(1, false)
	if (draw_button_label("bend/size/up", dx + 2 * (width + 4), dy, width, icons.PLUS, e_button.NORMAL, null, e_anchor.LEFT, setting_bend_gizmo_size >= 2, 4, "+"))
		action_bend_gizmo_size(.25, true)
	tab_next()

	context_menu_group_temp = e_context_group.BEND
	tab_frame_editor_buttons("frame_editor/bend")
	
	var snapval, def;
	snapval = (dragger_snap ? setting_snap_size_rotation : 0.1)
	def = tl_edit.model_part.bend_default_angle
	
	// Sliders
	var axis, axislen, axisname, wheelx, wheel, color;
	axislen = 0
	for (var i = X; i <= Z; i++)
		axislen += (tl_edit.model_part.bend_axis[i])
	
	if (!setting_z_is_up)
		axis = [ X, Z, Y ]
	else
		axis = [ X, Y, Z ]
	axisname = [ "x", "y", "z" ]
	
	if (axislen = 3)
		wheelx = [ floor(dx + dw/6), floor(dx + dw/2), floor(dx + dw - dw/6) ]
	else if (axislen = 2)
		wheelx = [ dx + floor(dw * 0.25), dx + floor(dw * 0.75), 0 ]
	else
		wheelx = [ dx + floor(dw * 0.5), 0, 0 ]
	wheel = 0
	
	color = [ c_control_cyan, setting_z_is_up ? c_axisyellow : c_axismagenta, setting_z_is_up ? c_axismagenta : c_axisyellow ]
	
	if (axislen > 0)
	{
		if (tab.transform.bend_sliders)
		{
			for (var i = 0; i < 3; i++)
			{
				axis_edit = axis[i]
				if (!tl_edit.model_part.bend_axis[axis_edit])
					continue
				
				tab_control_meter()
				draw_meter("frame_editor/bend/" + axisname[i], dx, dy, dw, tl_edit.value[e_value.BEND_ANGLE_X + axis_edit], tl_edit.model_part.bend_direction_min[axis_edit], tl_edit.model_part.bend_direction_max[axis_edit], def[X + axis_edit], snapval, tab.transform.tbx_bend[i], action_tl_frame_bend_angle)
				tab_next()
			}
		}
		else
		{
			if (!app.panel_compact)
			{
				tab_control_wheel()
			
				for (var i = 0; i < 3; i++)
				{
					axis_edit = axis[i]
					if (!tl_edit.model_part.bend_axis[axis_edit])
						continue
				
					draw_wheel("frame_editor/bend/wheel" + axisname[i], wheelx[wheel], dy + 24, color[axis_edit], tl_edit.value[e_value.BEND_ANGLE_X + axis_edit], tl_edit.model_part.bend_direction_min[axis_edit], tl_edit.model_part.bend_direction_max[axis_edit], def[X + axis_edit], snapval, tab.transform.tbx_bend[i], action_tl_frame_bend_angle)
					wheel++
				}
			
				tab_next()
			}
			
			for (var i = 0; i < 3; i++)
			{
				axis_edit = axis[i]
				if (!tl_edit.model_part.bend_axis[axis_edit])
					continue
				
				textfield_group_add("frame_editor/bend/" + axisname[i], tl_edit.value[e_value.BEND_ANGLE_X + axis_edit], def[X + axis_edit], action_tl_frame_bend_angle, axis_edit, tab.transform.tbx_bend[axis_edit], null, 0.1, tl_edit.model_part.bend_direction_min[axis_edit], tl_edit.model_part.bend_direction_max[axis_edit])
			}
			
			tab_control_textfield_group()
			draw_textfield_group("frame_editor/bend", (axislen = 1) ? floor(dx + dw/2 - dragger_width/2) : dx, dy, (axislen = 1) ? dragger_width : dw, 0.1, 0, 0, snapval, false, true, 2)
			tab_next()
		}
	}
	
	context_menu_group_temp = null
}

function action_bend_gizmo_size(value, add)
{
	setting_bend_gizmo_size = clamp(setting_bend_gizmo_size * add + value, .5, 2)
	settings_save()
	view_changed()
}
