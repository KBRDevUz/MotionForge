function tab_timeline_editor_physics()
{
	if (!physics_timeline_eligible(tl_edit) && tl_edit.physics_settings[0] = 0)
		return 0

    plugin_sdk_button("physics");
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
		tab_control(38)
		if (draw_button_label("physics/box", dx, dy, (dw - 4) / 2, null, tl_edit.physics_settings[1] = 0 ? e_button.FILLED : e_button.NORMAL))
		{
			axis_edit = 1
			action_tl_physics_value(0)
		}
		if (draw_button_label("physics/sphere", dx + (dw + 4) / 2, dy, (dw - 4) / 2, null, tl_edit.physics_settings[1] = 1 ? e_button.FILLED : e_button.NORMAL))
		{
			axis_edit = 1
			action_tl_physics_value(1)
		}
		tab_next()

		var labels, minimums, maximums, defaults;
		labels = [ "", "", "mass", "bounce", "friction", "damping", "velocity_x", setting_z_is_up ? "velocity_y" : "velocity_z", setting_z_is_up ? "velocity_z" : "velocity_y", "gravity_scale", "frames" ]
		minimums = [ 0, 0, 0.001, 0, 0, 0, -10000, -10000, -10000, 0, 1 ]
		maximums = [ 2, 1, 100000, 1, 2, 10, 10000, 10000, 10000, 10, min(900, floor(project_tempo * 30)) ]
		defaults = [ 0, 0, 1, 0.3, 0.5, 0.05, 0, 0, 0, 1, 120 ]
		for (var i = 2; i <= 10; i++)
		{
			if (mode = 2 && i != 3 && i != 4 && i != 10)
				continue
			axis_edit = i
			tab_control_dragger()
			draw_dragger("physics/" + labels[i], dx, dy, dragger_width, tl_edit.physics_settings[i], i = 10 ? 1 : 0.05, minimums[i], maximums[i], defaults[i], i = 10 ? 1 : 0.01, tab.info.tbx_physics[i], action_tl_physics_value)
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

