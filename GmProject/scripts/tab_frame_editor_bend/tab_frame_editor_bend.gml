// Only genuine authored bend channels can deform a mesh. Root selection
// exposes the compatible parts rather than hiding the entire Bend section.
function bend_timeline_supported(tl)
{
    if (tl = null || !instance_exists(tl) || tl.type != e_tl_type.MODEL_PART || tl.model_part = null)
        return false
    return tl.value_type[e_value_type.TRANSFORM_BEND] && tl.model_part.bend_part != null &&
        (tl.model_part.bend_axis[X] || tl.model_part.bend_axis[Y] || tl.model_part.bend_axis[Z])
}

function bend_model_root(tl)
{
    if (tl = null || !instance_exists(tl))
        return null
    if (tl.part_of != null && instance_exists(tl.part_of))
        return tl.part_of
    return tl
}

function bend_first_joint(tl)
{
    if (bend_timeline_supported(tl) && !tl.lock)
        return tl
    var root = bend_model_root(tl);
    if (root = null || root.part_list = null)
        return null
    for (var i = 0; i < ds_list_size(root.part_list); i++)
    {
        var joint = root.part_list[|i];
        if (bend_timeline_supported(joint) && !joint.lock)
            return joint
    }
    return null
}

function tab_bend_handle_size()
{
    tab_control(26)
    draw_label_value(dx, dy, dw, 24, "Bend handle size", string(round(setting_bend_gizmo_size * 100)) + "%")
    tab_next()
    tab_control(32)
    var width = max(1, floor((dw - 8) / 3));
    if (draw_button_label("bend/size/down", dx, dy, width, null, e_button.NORMAL, null, e_anchor.LEFT, setting_bend_gizmo_size <= .25, 4, "-"))
        action_bend_gizmo_size(-.25, true)
    if (draw_button_label("bend/size/reset", dx + width + 4, dy, width, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, false, 4, "100%"))
        action_bend_gizmo_size(1, false)
    if (draw_button_label("bend/size/up", dx + 2 * (width + 4), dy, width, icons.PLUS, e_button.NORMAL, null, e_anchor.LEFT, setting_bend_gizmo_size >= 4, 4, "+"))
        action_bend_gizmo_size(.25, true)
    tab_next()
}

function tab_frame_editor_bend()
{
    if (tl_edit = null || !instance_exists(tl_edit))
        return 0
    // For ordinary rigid shapes no bend deformation is advertised.
    var root = bend_model_root(tl_edit);
    if (root = null || (root.part_list = null && !bend_timeline_supported(tl_edit)))
        return 0
    tab_control(27)
    draw_label("Bend", dx, dy + 13, fa_left, fa_middle, c_text_main, 1, font_subheading)
    tab_next()
    tab_bend_handle_size()
    if (!bend_timeline_supported(tl_edit))
    {
        var first = bend_first_joint(root);
        tab_control(32)
        if (draw_button_label("bend/choose_joint", dx, dy, dw, icons.BEND, e_button.NORMAL, null, e_anchor.LEFT, first = null, 6, first = null ? "No editable bend joint in this model" : "Select bendable joint"))
        {
            action_view_tool(e_view_tool.BEND)
            return 0
        }
        tab_next()
        return 0
    }
    // The authored IK constraint overrides manual bend when active.
    if (tl_edit.value[e_value.IK_TARGET] != null && instance_exists(tl_edit.value[e_value.IK_TARGET]) && tl_edit.value[e_value.IK_BLEND] > 0)
    {
        tab_control(34)
        if (draw_button_label("bend/switch_fk", dx, dy, dw, icons.ROTATE, e_button.NORMAL, null, e_anchor.LEFT, tl_edit.lock, 6, "Switch to FK to bend manually"))
            action_tl_frame_ik_blend(0, false)
        tab_next()
    }
    else
    {
        tab_control(32)
        if (draw_button_label("bend/activate", dx, dy, dw, icons.BEND, (setting_tool_bend || setting_tool_transform) ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, tl_edit.lock, 6, "Bend tool"))
            action_view_tool(e_view_tool.BEND)
        tab_next()
    }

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
	setting_bend_gizmo_size = clamp(setting_bend_gizmo_size * add + value, .25, 4)
	settings_save()
	view_changed()
}
