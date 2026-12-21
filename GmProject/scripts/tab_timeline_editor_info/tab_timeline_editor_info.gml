function tab_timeline_editor_info()
{
	// Type and template
	var typename, create, labeloffset, button, buttonwid;
	typename = string_remove_newline(tl_edit.type_name)
	create = false
	button = ""
	labeloffset = 0
	buttonwid = 0

	if (tl_edit.type < e_temp_type.amount && (tl_edit.has_temp ||
		(tl_edit.part_root = null && !type_is_templated(tl_edit.type))))
	{
		tab_control(36)
		create = !tl_edit.has_temp
		button = "timeline_editor/" + (create ? "create" : "edit") + "_template"

		buttonwid = button_label_width(button)
		labeloffset = 4
	}
	else
		tab_control(28)

	draw_label_value(dx, dy + labeloffset, max(0, dw - buttonwid - (buttonwid > 0 ? 8 : 0)), ui_small_height, text_get("timeline_editor/type"), typename)
	
	if (button != "" && draw_button_label(button, dx + dw, dy, null, null, e_button.NORMAL, null, e_anchor.RIGHT))
	{
		if (create)
			action_tl_create_temp()
		else
			with (tl_edit.part_root = null ? tl_edit.temp : tl_edit.part_root.temp)
				temp_select_edit(true)
	}
	
	tab_next()
	
	// Effect
	if (tl_edit.type = e_tl_type.CAMERA_EFFECT)
	{
		tab_control_menu()
		draw_button_menu("timeline_editor/effect", e_menu.LIST, dx, dy, dw, 24, tl_edit.camera_effect_type, text_get("frame_editor/camera_effect/" + camera_effect_name_list[|tl_edit.camera_effect_type]), action_tl_camera_effect_type)
		tab_next()
	}
	
	// Name
	tab_control_textfield()
	tab.info.tbx_name.text = tl_edit.name
	draw_textfield("timeline_editor/name", dx, dy, dw, 24, tab.info.tbx_name, action_tl_name, string_remove_newline(tl_edit.display_name), "top")
	tab_next()
	
    // Quick motions are available on a preset wrapper and its controls.
    if (is_cpp() && tl_edit_amount = 1 && character_rig_for(tl_edit) != null)
    {
        tab_control(36)
        if (draw_button_label("character/motion",dx,dy,dw,icons.JOINT_SMALL,e_button.FILLED,null,e_anchor.LEFT,false,6,"Character Motion"))
            action_character_motion()
        tab_next()
    }

	// Animated
	if (tl_edit.type != e_tl_type.AUDIO_TRACK)
	{
		tab_control_checkbox()
		draw_switch("timeline_editor/animated", dx, dy, tl_edit.animated, action_tl_animated, "timeline_editor/animated_tip")
		tab_next()
	}
	
	// Rotation point is available in basic and advanced modes
	if (tl_edit.value_type[e_value_type.ROT_POINT])
	{
		tab_control(36)
		if (draw_button_label("timeline_editor/rot_point/center", dx, dy, (dw - 4) / 2))
			action_tl_rotpoint_all(point3D(0), 1)
		if (draw_button_label("timeline_editor/rot_point/base", dx + (dw + 4) / 2, dy, (dw - 4) / 2))
			action_tl_rotpoint_all(point3D(0), 2)
		tab_next()
		tab_control(34)
		if (draw_button_label("timeline_editor/rot_point/reset", dx, dy, dw))
			action_tl_rotpoint_all(point3D(0), 3)
		tab_next()
		tab_control_switch()
		draw_switch("timeline_editor/rot_point/custom", dx, dy, tl_edit.rot_point_custom, action_tl_rotpoint_custom)
		tab_next()
		
		if (tl_edit.rot_point_custom)
		{
			var snapval, mul, def;
			snapval = (dragger_snap ? setting_snap_size_position : snap_min)
			mul = max(1, point3D_distance(tl_edit.world_pos, cam_from)) / 500
			if (tl_edit.part_of = null && tl_edit.temp != null)
				def = tl_edit.temp.rot_point
			else
				def = point3D(0)
			
			axis_edit = X
			textfield_group_add("timeline_editor/rot_point/x", tl_edit.rot_point[axis_edit], def[axis_edit], action_tl_rotpoint, axis_edit, tab.info.tbx_rot_point_x)
			
			axis_edit = (setting_z_is_up ? Y : Z)
			textfield_group_add("timeline_editor/rot_point/y", tl_edit.rot_point[axis_edit], def[axis_edit], action_tl_rotpoint, axis_edit, tab.info.tbx_rot_point_y)
			
			axis_edit = (setting_z_is_up ? Z : Y)
			textfield_group_add("timeline_editor/rot_point/z", tl_edit.rot_point[axis_edit], def[axis_edit], action_tl_rotpoint, axis_edit, tab.info.tbx_rot_point_z)
			
			context_menu_group_temp = e_context_group.ROT_POINT
			
			tab_control_textfield_group()
			draw_textfield_group("timeline_editor/rotpoint", dx, dy, dw, mul, -no_limit, no_limit, snapval, false, true, 1)
			tab_next()
			
			context_menu_group_temp = null
            if (tl_edit_amount = 1 && !tl_edit.lock && tl_edit.value_type[e_value_type.TRANSFORM_POS])
            {
                tab_control_button_label()
                if (draw_button_label("timeline_editor/rot_point/move_gizmo", dx, dy, dw, null, e_button.NORMAL, null, e_anchor.LEFT, false, 8,
                    view_pivot_target = tl_edit ? "Done editing rotation point" : "Move rotation point (local)"))
                    view_pivot_target = view_pivot_target = tl_edit ? null : tl_edit
                tab_next()
            }
		}
	}
	tab_timeline_editor_rigging()
	tab_timeline_editor_physics()

}




// Rigid and imported skinned models keep their authored model-part hierarchy.
// This editor uses actual timeline joints; it never adds a dummy skin weight.
function tab_timeline_editor_rigging()
{
    if (tl_edit_amount != 1 || tl_edit = null || !instance_exists(tl_edit))
        return 0
    if (is_cpp() && rig_workspace_eligible(tl_edit))
    {
        tab_control(38)
        if (draw_button_label("rigging/workspace", dx, dy, dw, icons.JOINT_SMALL, e_button.FILLED, null, e_anchor.LEFT, false, 8, "Open Bone Editor"))
        {
            action_rig_workspace()
            return 0
        }
        tab_next()
    }
    if (is_cpp() && mesh_motion_available(tl_edit,false))
    {
        tab_control(38)
        if (draw_button_label("rigging/mesh_motion",dx,dy,dw,icons.JOINT_SMALL,e_button.FILLED,null,e_anchor.LEFT,false,8,"Cloth / Hair mesh physics"))
        {
            action_mesh_motion(false)
            return 0
        }
        tab_next()
    }
    if (is_cpp() && mesh_motion_is_live(tl_edit.model_mesh_motion_payload))
    {
        tab_control(28)
        draw_label_value(dx,dy,dw,ui_small_height,"Mesh preview",tl_edit.model_mesh_motion_status)
        tab_next()
    }
    if (is_cpp() && mesh_motion_available(tl_edit,true))
    {
        tab_control(36)
        if (draw_button_label("rigging/mesh_motion_reset",dx,dy,dw,icons.RESET,e_button.NORMAL,null,e_anchor.LEFT,false,8,"Remove mesh simulation"))
        {
            action_mesh_motion(true)
            return 0
        }
        tab_next()
    }
    if (is_cpp() && !tl_edit.lock && weight_paint_available(tl_edit,false))
    {
        tab_control(38)
        if (draw_button_label("rigging/weight_paint",dx,dy,dw,icons.JOINT_SMALL,e_button.FILLED,null,e_anchor.LEFT,false,8,"Weight Painting"))
        {
            action_weight_paint(false)
            return 0
        }
        tab_next()
    }
    if (is_cpp() && !tl_edit.lock && weight_paint_available(tl_edit,true))
    {
        tab_control(36)
        if (draw_button_label("rigging/weight_reset",dx,dy,dw,icons.RESET,e_button.NORMAL,null,e_anchor.LEFT,false,8,"Reset saved skin weights"))
        {
            action_weight_paint(true)
            return 0
        }
        tab_next()
    }
    var rig = tl_edit.part_of != null ? tl_edit.part_of : tl_edit;
    if (!instance_exists(rig))
        return 0
    var count = rig.part_list = null ? 0 : ds_list_size(rig.part_list);
    var rigidroot = rigid_bone_root(tl_edit);
    if (count = 0 && rigidroot = null && tl_edit.part_of = null &&
        (tl_edit.type = e_tl_type.MODEL || tl_edit.type = e_tl_type.CHARACTER || physics_timeline_eligible(tl_edit)))
    {
        tab_control(28)
        draw_label("Rigging / Skeleton", dx, dy + 14, fa_left, fa_middle, c_text_main, 1, font_subheading)
        tab_next()
        tab_control(36)
        if (draw_button_label("rigging/create", dx, dy, dw, icons.JOINT_SMALL, e_button.FILLED, null, e_anchor.LEFT, tl_edit.lock, 8, "Create rigid rig"))
            action_tl_folder(1)
        tab_next()
        return 0
    }

    if (rigidroot != null)
    {
        tab_control(28)
        draw_label("Rigid bone hierarchy", dx, dy + 14, fa_left, fa_middle, c_text_main, 1, font_subheading)
        tab_next()
        if (tl_edit.rig_bone)
        {
            tab_control(36)
            if (draw_button_label("rigging/add_child", dx, dy, dw, icons.PLUS, e_button.FILLED, null, e_anchor.LEFT, tl_edit.lock, 8, "Add child bone"))
            {
                action_tl_folder(2)
                return 0
            }
            tab_next()
            tab_control(36)
            if (draw_button_label("rigging/capture_rest", dx, dy, dw, icons.JOINT_SMALL, e_button.NORMAL, null, e_anchor.LEFT, !rigid_bone_editable(), 8, "Capture rigid rest pose"))
                action_rigid_bone_capture()
            tab_next()
            tab_control(36)
            if (draw_button_label("rigging/restore_rest", dx, dy, dw, icons.RESET, e_button.NORMAL, null, e_anchor.LEFT, !rigid_bone_pose_editable() || array_length(tl_edit.rig_rest_pose) != 9, 8, "Restore rigid rest pose"))
                action_rigid_bone_restore()
            tab_next()
            tab_control(36)
            if (draw_button_label("rigging/mirror_x", dx, dy, dw, icons.ROTATE, e_button.NORMAL, null, e_anchor.LEFT, !rigid_bone_pose_editable(), 8, "Mirror local X pose"))
                action_rigid_bone_mirror_x()
            tab_next()
            var leaf = ds_list_size(tl_edit.tree_list) = 0;
            tab_control(36)
            if (draw_button_label("rigging/duplicate_branch", dx, dy, dw, icons.DUPLICATE, e_button.NORMAL, null, e_anchor.LEFT, !rigid_bone_editable() || !rigid_bone_branch_copyable(tl_edit), 8, leaf ? "Duplicate bone" : "Duplicate bone branch"))
            {
                action_rigid_bone_duplicate_branch()
                return 0
            }
            tab_next()
            tab_control(36)
            if (draw_button_label("rigging/delete_leaf", dx, dy, dw, icons.DELETE, e_button.NORMAL, null, e_anchor.LEFT, !leaf || !rigid_bone_editable(), 8, "Delete empty bone"))
            {
                action_rigid_bone_delete_leaf()
                return 0
            }
            tab_next()
        }
        else
        {
            tab_control(36)
            if (draw_button_label("rigging/select_rigid", dx, dy, dw, icons.JOINT_SMALL, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Select rig root"))
            {
                action_tl_select_single(rigidroot)
                return 0
            }
            tab_next()
        }
        tab_control(36)
        if (draw_button_label("rigging/rigid_overlay", dx, dy, dw, icons.JOINT_SMALL, setting_rig_overlay ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, setting_rig_overlay ? "Hide bones" : "Show bones"))
        {
            setting_rig_overlay = !setting_rig_overlay
            settings_save()
            view_changed()
        }
        tab_next()
        var section = "rigging/rigid_parts";
        var expanded = ds_map_exists(collapse_map, section) && collapse_map[?section];
        tab_control(31)
        if (draw_button_label(section, dx, dy, dw, icons.JOINT_SMALL, e_button.NORMAL, null, e_anchor.LEFT, false, 6, expanded ? "Hide bone list" : "Show bone list"))
            collapse_map[?section] = !expanded
        tab_next()
        if (!expanded) return 0
        var shown = 0;
        for (var i = 0; i < ds_list_size(project_timeline_list) && shown < 1024; i++)
        {
            var bone = project_timeline_list[|i];
            if (!bone.rig_bone || rigid_bone_root(bone) != rigidroot)
                continue
            shown++
            tab_control(31)
            if (draw_button_label("rigging/rigid_select/" + string(bone.save_id), dx, dy, dw, icons.JOINT_SMALL, bone.selected ? e_button.FILLED : e_button.NO_FILL, null, e_anchor.LEFT, false, 6, string_limit(string_remove_newline(bone.display_name), max(1, dw - 42))))
            {
                action_tl_select_single(bone)
                return 0
            }
            tab_next()
        }
    }
    if (count = 0)
        return 0

    tab_control(28)
    draw_label("Rigging / Skeleton", dx, dy + 14, fa_left, fa_middle, c_text_main, 1, font_subheading)
    tab_next()
    tab_control(36)
    if (draw_button_label("rigging/overlay", dx, dy, dw, icons.JOINT_SMALL, setting_rig_overlay ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, setting_rig_overlay ? "Hide joint overlay" : "Show joint overlay"))
    {
        setting_rig_overlay = !setting_rig_overlay
        settings_save()
        view_changed()
    }
    tab_next()
    if (setting_rig_overlay)
    {
        tab_control(24)
        draw_label(string_limit("Ctrl-click a joint in the viewport", dw), dx, dy + 12, fa_left, fa_middle, c_text_secondary, 1, font_label)
        tab_next()
    }
    if (tl_edit = rig && !rig.lock)
    {
        tab_control(36)
        if (draw_button_label("rigging/rigid_pivot", dx, dy, dw, icons.PLUS, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Wrap in rigid pivot"))
        {
            action_tl_folder(1)
            return 0
        }
        tab_next()
    }
    tab_control(26)
    if (tl_edit != rig && draw_button_label("rigging/root", dx, dy, dw, icons.ARROW_LEFT, e_button.NO_FILL, null, e_anchor.LEFT, false, 8, "Select model root"))
    {
        action_tl_select_single(rig)
        return 0
    }
    tab_next()
    var section = "rigging/model_parts";
    var expanded = ds_map_exists(collapse_map, section) && collapse_map[?section];
    tab_control(31)
    if (draw_button_label(section, dx, dy, dw, icons.JOINT_SMALL, e_button.NORMAL, null, e_anchor.LEFT, false, 6, (expanded ? "Hide model parts (" : "Show model parts (") + string(count) + ")"))
        collapse_map[?section] = !expanded
    tab_next()
    if (!expanded) return 0
    // The existing scrollable inspector handles all displayed rows.
    for (var i = 0; i < min(count, 1024); i++)
    {
        var joint = rig.part_list[|i];
        if (!instance_exists(joint) || joint.type != e_tl_type.MODEL_PART || string_pos("_material_", joint.model_part_name) > 0)
            continue
        tab_control(31)
        if (draw_button_label("rigging/select/" + string(joint.save_id), dx, dy, dw, icons.JOINT_SMALL, joint.selected ? e_button.FILLED : e_button.NO_FILL, null, e_anchor.LEFT, false, 6, string_limit(string_remove_newline(joint.display_name), max(1, dw - 42))))
        {
            action_tl_select_single(joint)
            return 0
        }
        tab_next()
    }
    if (count > 1024)
    {
        tab_control(26)
        draw_label("Additional parts are available in the timeline", dx, dy + 13, fa_left, fa_middle, c_text_secondary, 1, font_label)
        tab_next()
    }
}


// Resolve the outermost marked rigid transform through the real Outliner.
function rigid_bone_root(tl)
{
    var result = null;
    for (var depth = 0; depth < 256; depth++)
    {
        if (tl = null || tl = app || !instance_exists(tl))
            break
        if (tl.rig_bone)
            result = tl
        tl = tl.parent
    }
    return result
}

