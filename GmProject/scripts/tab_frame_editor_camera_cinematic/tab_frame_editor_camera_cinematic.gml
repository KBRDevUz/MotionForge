function tab_frame_editor_camera_cinematic()
{
	tab_control_switch();
	draw_button_collapse("camera/cinematic", collapse_map[?"camera/cinematic"], null, true, "camera/cinematic");
	tab_next();
	if (!collapse_map[?"camera/cinematic"])
		return 0;
	tab_collapse_start();

	// Lens squeeze is a projection property and can be animated normally
	tab_control_dragger();
	draw_dragger("camera/cinematic/squeeze", dx, dy, dragger_width, tl_edit.value[e_value.CAM_LENS_SQUEEZE], 0.01, 0.25, 4, 1, 0.01, tab.camera.tbx_lens_squeeze, action_camera_cinematic_squeeze);
	tab_next();
	tab_control_togglebutton();
	togglebutton_add("camera/cinematic/lens_spherical", null, 0, abs(tl_edit.value[e_value.CAM_LENS_SQUEEZE] - 1) < 0.001, action_camera_cinematic_lens);
	togglebutton_add("camera/cinematic/lens_133", null, 1, abs(tl_edit.value[e_value.CAM_LENS_SQUEEZE] - 1.33) < 0.001, action_camera_cinematic_lens);
	togglebutton_add("camera/cinematic/lens_200", null, 2, abs(tl_edit.value[e_value.CAM_LENS_SQUEEZE] - 2) < 0.001, action_camera_cinematic_lens);
	draw_togglebutton("camera/cinematic/lens", dx, dy);
	tab_next();
	camera_cinematic_caption("camera/cinematic/squeeze_note");

	// Reuse native target and spline controls, including their keyframes and undo
	tab_frame_editor_look_at();
	tab_frame_editor_path();

	tab_control_dragger();
	draw_dragger("camera/cinematic/duration", dx, dy, dragger_width, tab.camera.cinematic_duration, 0.1, 0.1, 30, 3, 0.1, tab.camera.tbx_cinematic_duration, action_camera_cinematic_duration);
	tab_next();
	tab_control_dragger();
	draw_dragger("camera/cinematic/distance", dx, dy, dragger_width, tab.camera.cinematic_distance, 1, 0.01, 100000, 32, 0.01, tab.camera.tbx_cinematic_distance, action_camera_cinematic_distance);
	tab_next();

	var names = ["push", "pull", "truck_left", "truck_right", "crane", "orbit_left", "orbit_right", "path"];
	for (var row = 0; row < 4; row++)
	{
		tab_control_togglebutton();
		for (var column = 0; column < 2; column++)
		{
			var preset = row * 2 + column;
			togglebutton_add("camera/cinematic/" + names[preset], null, preset, tab.camera.cinematic_preset == preset, action_camera_cinematic_select);
		}
		draw_togglebutton("camera/cinematic/move" + string(row), dx, dy);
		tab_next();
	}

	var status = camera_cinematic_preset_status(tl_edit, tab.camera.cinematic_preset, max(0, round(app.timeline_marker)), max(1, round(tab.camera.cinematic_duration * max(0.0001, app.project_tempo))));
	tab_control_button_label();
	draw_button_label("camera/cinematic/apply", dx, dy, dw, null, e_button.FILLED, action_camera_cinematic_apply, e_anchor.LEFT, status != "");
	tab_next();
	camera_cinematic_caption(status == "" ? "camera/cinematic/preset_note" : status);
	tab_collapse_end();
}

function camera_cinematic_caption(key)
{
	var caption = text_get(key);
	draw_set_font(font_label);
	draw_label(caption, dx, dy, fa_left, fa_top, c_text_secondary, a_text_secondary, font_label, -1, dw);
	dy += string_height_ext(caption, -1, dw) + 8;
}
