function tab_frame_editor_ik()
{
	if (tl_edit.type != e_tl_type.MODEL_PART || !tl_edit.value_type[e_value_type.TRANSFORM_BEND] || tl_edit.model_part = null || tl_edit.model_part.ik_supported = false)
		return 0
	
	tab_control_switch()
	draw_button_collapse("frame_editor/ik", collapse_map[?"frame_editor/ik"], null, true, "frame_editor/ik", "frame_editor/ik/tip")
	tab_next()
	
	if (collapse_map[?"frame_editor/ik"])
	{
		tab_collapse_start()
		
		
		// Target object
		if (tl_edit.value[e_value.IK_TARGET] != null && instance_exists(tl_edit.value[e_value.IK_TARGET]))
			content_text = tl_edit.value[e_value.IK_TARGET].display_name
		else
			content_text = text_get("list/none")
		
		tab_control_menu()
		draw_button_menu("frame_editor/ik/target", e_menu.TIMELINE, dx, dy, dw, 24, tl_edit.value[e_value.IK_TARGET], content_text, action_tl_frame_ik_target)
		tab_next()
		
		// Pole target object
		if (tl_edit.value[e_value.IK_TARGET_ANGLE] != null && instance_exists(tl_edit.value[e_value.IK_TARGET_ANGLE]))
			content_text = tl_edit.value[e_value.IK_TARGET_ANGLE].display_name
		else
			content_text = text_get("list/none")
		
		tab_control_menu()
		draw_button_menu("frame_editor/ik/angle_target", e_menu.TIMELINE, dx, dy, dw, 24, tl_edit.value[e_value.IK_TARGET_ANGLE], content_text, action_tl_frame_ik_target_angle, tl_edit.value[e_value.IK_TARGET] = null)
		tab_next()
		
		// Angle offset
		tab_control_dragger()
		draw_dragger("frame_editor/ik/angle_offset", dx, dy, dragger_width, tl_edit.value[e_value.IK_ANGLE_OFFSET], 0.1, -no_limit, no_limit, 0, snap_min, tab.constraints.tbx_ik_angle_offset, action_tl_frame_ik_angle_offset, null, true, tl_edit.value[e_value.IK_TARGET] = null || tl_edit.value[e_value.IK_TARGET_ANGLE] = null)
		tab_next()
		
		// A switch writes an ordinary animated blend key, preserving the target.
        tab_control(36)
        var modewidth = (dw - 4) / 2;
        if (draw_button_label("rigging/fk", dx, dy, modewidth, null, tl_edit.value[e_value.IK_BLEND] <= 0 ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, "FK"))
            action_tl_frame_ik_blend(0, false)
        if (draw_button_label("rigging/ik", dx + modewidth + 4, dy, modewidth, null, tl_edit.value[e_value.IK_BLEND] >= 1 ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, tl_edit.value[e_value.IK_TARGET] = null, 8, "IK"))
            action_tl_frame_ik_blend(100, false)
        tab_next()

        // Blend
		tab_control_meter()
		draw_meter("frame_editor/ik/blend", dx, dy, dw, round(tl_edit.value[e_value.IK_BLEND] * 100), 0, 100, 100, 1, tab.constraints.tbx_ik_blend, action_tl_frame_ik_blend)
		tab_next()
		
		tab_collapse_end()
	}
}

