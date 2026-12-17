function tab_frame_editor_light()
{
    plugin_sdk_button("light");
	context_menu_group_temp = e_context_group.LIGHT
    draw_light_studio()
	
	tab_control_color()
	draw_button_color("frame_editor/light/color", dx, dy, dw, tl_edit.value[e_value.LIGHT_COLOR], c_white, false, action_tl_frame_light_color)
	tab_next()
	
	tab_control_dragger()
	draw_dragger("frame_editor/light/size", dx, dy, dragger_width, tl_edit.value[e_value.LIGHT_SIZE], .05, 0, no_limit, 2, .05, tab.light.tbx_size, action_tl_frame_light_size)
	tab_next()
	
	tab_control_dragger()
	draw_dragger("frame_editor/light/range", dx, dy, dragger_width, tl_edit.value[e_value.LIGHT_RANGE], max(.01, tl_edit.value[e_value.LIGHT_RANGE] / 100), 1.01, no_limit, 250, 0, tab.light.tbx_range, action_tl_frame_light_range)
	tab_next()
	
	if (!tl_edit.realistic_falloff)
	{
		tab_control_meter()
		draw_meter("frame_editor/light/fade_size", dx, dy, dw, floor(tl_edit.value[e_value.LIGHT_FADE_SIZE] * 100), 0, 100, 50, 1, tab.light.tbx_fade_size, action_tl_frame_light_fade_size)
		tab_next()
	}
	
	if (tab.light.has_spotlight)
	{
		tab_control_meter()
		draw_meter("frame_editor/light/spot_radius", dx, dy, dw, tl_edit.value[e_value.LIGHT_SPOT_RADIUS], 1, 150, 50, 1, tab.light.tbx_spot_radius, action_tl_frame_light_spot_radius)
		tab_next()
		
		tab_control_meter()
		draw_meter("frame_editor/light/spot_sharpness", dx, dy, dw, floor(tl_edit.value[e_value.LIGHT_SPOT_SHARPNESS] * 100), 0, 100, 50, 1, tab.light.tbx_spot_sharpness, action_tl_frame_light_spot_sharpness)
		tab_next()
	}

	tab_control_dragger()
	draw_dragger("frame_editor/light/strength", dx, dy, dragger_width, floor(tl_edit.value[e_value.LIGHT_STRENGTH] * 100), 0.1, 0, no_limit, 100, 1, tab.light.tbx_strength, action_tl_frame_light_strength)
	tab_next()

	tab_control_dragger()
	draw_dragger("frame_editor/light/specular_strength", dx, dy, dragger_width, floor(tl_edit.value[e_value.LIGHT_SPECULAR_STRENGTH] * 100), 0.1, 0, no_limit, 100, 1, tab.light.tbx_specular_strength, action_tl_frame_light_specular_strength)
	tab_next()

	if (tab.light.has_spotlight)
	{
		var texobj, tex;
		texobj = tl_edit.value[e_value.TEXTURE_OBJ]
		tex = null
		if (texobj != null)
		{
			content_text = texobj.display_name
			tex = texobj.texture
		}
		else
			content_text = text_get("list/none")
		if (texobj = null)
			content_text = text_get("list/default", content_text)

		tab_control_menu(ui_large_height)
		draw_button_menu("frame_editor/light/gobo/texture", e_menu.LIST, dx, dy, dw, ui_large_height, texobj, content_text, action_tl_frame_texture_obj, false, tex)
		tab_next()

		if (texobj != null)
		{
			axis_edit = X
			textfield_group_add("frame_editor/light/gobo/offset/x", tl_edit.value[e_value.LIGHT_SPOT_GOBO_H_OFFSET], 0, action_tl_frame_light_spot_gobo_offset, axis_edit, tab.light.tbx_spot_gobo_offset, null, 0.1, -no_limit, no_limit)
			axis_edit = Y
			textfield_group_add("frame_editor/light/gobo/offset/y", tl_edit.value[e_value.LIGHT_SPOT_GOBO_V_OFFSET], 0, action_tl_frame_light_spot_gobo_offset, axis_edit, tab.light.tbx_spot_gobo_offset, null, 0.1, -no_limit, no_limit)
			tab_control_textfield_group(true)
			draw_textfield_group("frame_editor/light/gobo/offset", dx, dy, dw, null, null, null, snap_min, true, 1, 3)
			tab_next()

			axis_edit = X
			textfield_group_add("frame_editor/light/gobo/repeat/x", tl_edit.value[e_value.LIGHT_SPOT_GOBO_H_REPEAT], 1, action_tl_frame_light_spot_gobo_repeat, axis_edit, tab.light.tbx_spot_gobo_repeat, null, 0.1, 0, no_limit)
			axis_edit = Y
			textfield_group_add("frame_editor/light/gobo/repeat/y", tl_edit.value[e_value.LIGHT_SPOT_GOBO_V_REPEAT], 1, action_tl_frame_light_spot_gobo_repeat, axis_edit, tab.light.tbx_spot_gobo_repeat, null, 0.1, 0, no_limit)
			tab_control_textfield_group(true)
			draw_textfield_group("frame_editor/light/gobo/repeat", dx, dy, dw, null, null, null, snap_min, true, 1, 3)
			tab_next()
		}
	}
	
	context_menu_group_temp = null
}


// Real timeline values: color presets and studio roles are saved and keyframed normally.
function draw_light_studio()
{
    tab_control(30)
    var title = tl_edit.type = e_tl_type.SPOT_LIGHT ? "Spot light" : "Point light";
    draw_control_surface(dx, dy, dw, 26, c_level_top, c_border, a_border, 1, 5)
    draw_label(title, dx + 8, dy + 13, fa_left, fa_middle, c_text_main, 1, font_value)
    draw_button_surface(dx + max(4, dw - 25), dy + 5, 16, 16, tl_edit.value[e_value.LIGHT_COLOR], 1, 4)
    tab_next()

    tab_control(18)
    draw_label("Color temperature (approx.)", dx, dy + 8, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
    tab_next()
    var colors = [make_color_rgb(255,166,87), make_color_rgb(255,219,186), make_color_rgb(255,249,253), make_color_rgb(214,228,255)];
    var labels = ["2700 K", "4500 K", "6500 K", "9000 K"];
    var cols = dw >= 280 ? 4 : (dw >= 135 ? 2 : 1);
    var cell = max(1, floor((dw - (cols - 1) * 4) / cols));
    tab_control(ceil(4 / cols) * 38)
    for (var i = 0; i < 4; i++)
    {
        var bx = dx + (i mod cols) * (cell + 4);
        var by = dy + (i div cols) * 38;
        if (draw_button_label("light/temperature/" + string(i), bx, by, cell, null,
            tl_edit.value[e_value.LIGHT_COLOR] = colors[i] ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, tl_edit.lock || tl_edit_amount != 1, 4, labels[i]))
            action_tl_frame_light_color(colors[i])
        if (app_mouse_box(bx, by, cell, 34, "place"))
            tip_set("Set approximate light color to " + labels[i], bx, by, cell, 34)
    }
    tab_next()
    tab_control(18)
    draw_label("Studio light presets", dx, dy + 8, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
    tab_next()
    var names = ["Key light", "Fill light", "Rim light"];
    cols = dw >= 240 ? 3 : (dw >= 155 ? 2 : 1)
    cell = max(1, floor((dw - (cols - 1) * 4) / cols))
    tab_control(ceil(3 / cols) * 38)
    for (var i = 0; i < 3; i++)
        if (draw_button_label("light/studio/" + string(i), dx + (i mod cols) * (cell + 4), dy + (i div cols) * 38,
            cell, null, e_button.NORMAL, null, e_anchor.LEFT, tl_edit.lock || tl_edit_amount != 1, 4, names[i]))
            action_light_studio_preset(i)
    tab_next()

    tab_control_checkbox()
    draw_checkbox("timeline_editor/render_shadows", dx, dy, tl_edit.shadows, action_tl_shadows, "timeline_editor/render_shadows_tip")
    tab_next()
    tab_control_checkbox()
    draw_checkbox("timeline_editor/realistic_falloff", dx, dy, tl_edit.realistic_falloff, action_tl_realistic_falloff, "timeline_editor/realistic_falloff_tip")
    tab_next()
    draw_tooltip_label("", icons.INFO, e_toast.INFO, fa_left, "Realistic falloff and shadows use the selected renderer. Quick mode may omit advanced shading.")
}

function action_light_studio_preset(index)
{
    if (tl_edit = null || tl_edit.lock || tl_edit_amount != 1 || !type_is_light(tl_edit.type) || index < 0 || index > 2) return 0;
    // Relative art-direction controls, not calibrated watts or lumens.
    var presets = [[1.25,2,1,55,.60],[.45,5,.45,85,.28],[1.5,1,1.2,35,.78]];
    var values = presets[index];
    tl_value_set_start(action_light_studio_preset, false)
    tl_value_set(e_value.LIGHT_STRENGTH, values[0], false)
    tl_value_set(e_value.LIGHT_SIZE, values[1], false)
    tl_value_set(e_value.LIGHT_SPECULAR_STRENGTH, values[2], false)
    if (tl_edit.type = e_tl_type.SPOT_LIGHT)
    {
        tl_value_set(e_value.LIGHT_SPOT_RADIUS, values[3], false)
        tl_value_set(e_value.LIGHT_SPOT_SHARPNESS, values[4], false)
    }
    tl_value_set_done()
}
