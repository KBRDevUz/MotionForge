function tab_timeline_editor_physics()
{
    if (is_cpp() && tl_edit_amount >= 2)
    {
        tab_control(38)
        if (draw_button_label("physics/secondary_motion",dx,dy,dw,icons.JOINT_SMALL,e_button.FILLED,null,e_anchor.LEFT,false,8,"Secondary Motion Studio"))
        {
            action_secondary_motion()
            return 0
        }
        tab_next()
    }
	if (!physics_timeline_eligible(tl_edit) && tl_edit.physics_settings[0] = 0)
		return 0

	var mode = tl_edit.physics_settings[0];
	tab_control(28)
	draw_label_value(dx, dy, dw, ui_small_height, text_get("physics/title"), text_get("physics/mode_" + string(mode)))
	tab_next()

	tab_control(38)
	var buttonwidth = (dw - 8) / 3;
	for (var i = 0; i < 3; i++)
	{
		if (draw_button_label("physics/mode_" + string(i), dx + i * (buttonwidth + 4), dy, buttonwidth, null, mode = i ? e_button.FILLED : e_button.NORMAL))
		{
			axis_edit = 0
			action_tl_physics_value(i)
		}
	}
	tab_next()

	if (!physics_timeline_eligible(tl_edit))
		return 0

	if (mode != 0)
	{
		// Compact, explicit collider selection. Auto resolves primitive shapes.
		var colliders = [ "box", "sphere", "cylinder", "cone", "torus", "auto" ];
		for (var row = 0; row < 3; row++)
		{
			tab_control(36)
			for (var col = 0; col < 2; col++)
			{
				var collider = row * 2 + col;
				if (draw_button_label("physics/" + colliders[collider], dx + col * (dw + 4) / 2, dy,
					(dw - 4) / 2, null, tl_edit.physics_settings[1] = collider ? e_button.FILLED : e_button.NORMAL))
				{
					axis_edit = 1
					action_tl_physics_value(collider)
				}
			}
			tab_next()
		}

		var labels, minimums, maximums, defaults;
		labels = [ "", "", "mass", "bounce", "friction", "damping", "velocity_x", setting_z_is_up ? "velocity_y" : "velocity_z", setting_z_is_up ? "velocity_z" : "velocity_y", "gravity_scale", "frames", "launch_frame" ]
		minimums = [ 0, 0, 0.001, 0, 0, 0, -10000, -10000, -10000, 0, 1, 0 ]
		maximums = [ 2, 5, 100000, 1, 2, 10, 10000, 10000, 10000, 10, min(900, floor(project_tempo * 30)), 900 ]
		defaults = [ 0, 5, 1, 0.3, 0.5, 0.05, 0, 0, 0, 1, 120, 0 ]
		for (var i = 2; i <= 11; i++)
		{
			if (mode = 2 && i != 3 && i != 4 && i != 10)
				continue
			axis_edit = i
			tab_control_dragger()
			draw_dragger("physics/" + labels[i], dx, dy, dragger_width, tl_edit.physics_settings[i], i >= 10 ? 1 : 0.05, minimums[i], maximums[i], defaults[i], i >= 10 ? 1 : 0.01, tab.info.tbx_physics[i], action_tl_physics_value)
			tab_next()
		}

        if (mode = 1)
        {
            tab_control(24)
            draw_label(text_get("physics/wind/title"), dx, dy + 12, fa_left, fa_middle, c_text_main, 1, font_subheading)
            tab_next()
            var windaxes = [ "X", setting_z_is_up ? "Y" : "Z", setting_z_is_up ? "Z" : "Y" ];
            for (var i = 15; i <= 17; i++)
            {
                tab_control_dragger()
                axis_edit = i
                draw_label(windaxes[i - 15], dx, dy + ui_small_height / 2, fa_left, fa_middle, c_text_secondary, 1, font_label)
                draw_dragger("physics/wind/" + string(i), dx + dw - dragger_width, dy, dragger_width, tl_edit.physics_settings[i], 0.5, -10000, 10000, 0, 0.1, tab.info.tbx_physics[i], action_tl_physics_value, 0, false)
                tab_next()
            }
        }
        if (tl_edit.physics_link != "" && mode = 1)
        {
            tab_control(24)
            draw_label(text_get("physics/constraint/title"), dx, dy + 12, fa_left, fa_middle, c_text_main, 1, font_subheading)
            tab_next()
            var jointlabels = [ text_get("physics/constraint/12"), text_get("physics/constraint/13") ];
            for (var i = 12; i <= 13; i++)
            {
                tab_control_dragger()
                axis_edit = i
                draw_label(string_limit(jointlabels[i - 12], max(1, dw - dragger_width - 8)), dx, dy + ui_small_height / 2, fa_left, fa_middle, c_text_secondary, 1, font_label)
                draw_dragger("physics/constraint/" + string(i), dx + dw - dragger_width, dy, dragger_width, tl_edit.physics_settings[i], 0.01, 0, 1, 1, 0.01, tab.info.tbx_physics[i], action_tl_physics_value, 0, false)
                tab_next()
            }
            tab_control(36)
            if (draw_button_label("physics/constraint/collision", dx, dy, dw, null, tl_edit.physics_settings[14] ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8, text_get(tl_edit.physics_settings[14] ? "physics/constraint/collision_on" : "physics/constraint/collision_off")))
            {
                axis_edit = 14
                action_tl_physics_value(!tl_edit.physics_settings[14])
            }
            tab_next()
        }

        tab_control(38)
        draw_button_label("physics/bake", dx, dy, dw, null, e_button.FILLED, action_tl_physics_bake)
		tab_next()
	}

	tab_control(38)
	if (draw_button_label("physics/chain", dx, dy, dw, null, e_button.NORMAL, null, e_anchor.LEFT, tl_edit_amount < 2))
		action_tl_physics_chain()
	tab_next()

	if (tl_edit.physics_link != "")
	{
		tab_control(38)
		if (draw_button_label("physics/unlink", dx, dy, dw))
			action_tl_physics_chain(true)
		tab_next()
	}
}



