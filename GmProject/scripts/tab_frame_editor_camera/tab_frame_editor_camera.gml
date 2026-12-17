function tab_frame_editor_camera()
{
    plugin_sdk_button("camera");
	// FOV
	tab_control_dragger()
	draw_dragger("frame_editor/camera/fov", dx, dy, dragger_width, tl_edit.value[e_value.CAM_FOV], 1, 1, 170, 45, 0, tab.camera.tbx_fov, action_tl_frame_cam_fov)
	tab_next()
	
	// Camera size (Advanced mode only)
	if (setting_advanced_mode)
	{
		if (tl_edit.value[e_value.CAM_SIZE_USE_PROJECT]) // Use project settings
		{
			tab.camera.video_template = null
			content_text = text_get("frame_editor/camera/video_size/use_project")
		}
		else
		{
			if (tab.camera.video_template = null)
				tab.camera.video_template = find_videotemplate(tl_edit.value[e_value.CAM_WIDTH], tl_edit.value[e_value.CAM_HEIGHT])
			
			if (tab.camera.video_template > 0) // Use template
				content_text = text_get("project/video_size_template/" + tab.camera.video_template.name) + " (" + string(tab.camera.video_template.width) + "x" + string(tab.camera.video_template.height) + ")"
			else // Use custom
				content_text = text_get("project/video_size_custom")
		}
		
		tab_control_menu()
		draw_button_menu("frame_editor/camera/video_size", e_menu.LIST, dx, dy, dw, 24, tl_edit.value[e_value.CAM_SIZE_USE_PROJECT] ? null : tab.camera.video_template, content_text, action_tl_frame_cam_video_template)
		tab_next()
		
		// Custom
		if (tab.camera.video_template = 0)
		{
			textfield_group_add("frame_editor/camera/video_size/custom_width", tl_edit.value[e_value.CAM_WIDTH], 1280, action_tl_frame_cam_width, X, tab.camera.tbx_video_size_custom_width, null, 1)
			textfield_group_add("frame_editor/camera/video_size/custom_height", tl_edit.value[e_value.CAM_HEIGHT], 720, action_tl_frame_cam_height, X, tab.camera.tbx_video_size_custom_height, null, 1)
			
			tab_control_textfield_group()
			draw_textfield_group("frame_editor/camera/video_size/custom", dx, dy, dw, 1, 1, no_limit, 1)
			tab_next()
			
			tab_control_switch()
			draw_switch("frame_editor/camera/video_size/custom_keep_aspect_ratio", dx, dy, tl_edit.value[e_value.CAM_SIZE_KEEP_ASPECT_RATIO], action_tl_frame_cam_size_keep_aspect_ratio)
			tab_next()
			
			dy += 8
		}
	}
	
	// Rotate around point
	tab_control_switch()
	draw_button_collapse("frame_editor/rotatepoint", collapse_map[?"frame_editor/rotatepoint"], action_tl_frame_cam_rotate, tl_edit.value[e_value.CAM_ROTATE], "frame_editor/camera/rotate")
	tab_next()

	if (tl_edit.value[e_value.CAM_ROTATE] && collapse_map[?"frame_editor/rotatepoint"])
	{
		tab_collapse_start()
		
		// XY / Z angle wheels
		var snapval = (dragger_snap ? setting_snap_size_rotation : 0.1);
		
		tab_control_wheel()
		axis_edit = setting_z_is_up ? Y : Z
		draw_wheel("frame_editor/camera/rotate/anglexywheel", dx + floor(dw * 0.25), dy + 24, c_control_yellow, tl_edit.value[e_value.CAM_ROTATE_ANGLE_XY], -no_limit, no_limit, 0, snapval, tab.camera.tbx_rotate_angle_xy, action_tl_frame_cam_rotate_angle_xy)
		axis_edit = X
		draw_wheel("frame_editor/camera/rotate/anglezwheel", dx + floor(dw * 0.75), dy + 24, c_control_cyan, tl_edit.value[e_value.CAM_ROTATE_ANGLE_Z], -no_limit, no_limit, 0, snapval, tab.camera.tbx_rotate_angle_z, action_tl_frame_cam_rotate_angle_z)
		tab_next()
		
		// Textboxes
		axis_edit = setting_z_is_up ? Y : Z
		textfield_group_add(setting_z_is_up ? "frame_editor/camera/rotate/angle_xy" : "frame_editor/camera/rotate/angle_xz", tl_edit.value[e_value.CAM_ROTATE_ANGLE_XY], 0, action_tl_frame_cam_rotate_angle_xy, axis_edit, tab.camera.tbx_rotate_angle_xy, null, .1, -no_limit, no_limit)
		axis_edit = X
		textfield_group_add(setting_z_is_up ? "frame_editor/camera/rotate/angle_z" : "frame_editor/camera/rotate/angle_y", tl_edit.value[e_value.CAM_ROTATE_ANGLE_Z], 0, action_tl_frame_cam_rotate_angle_z, axis_edit, tab.camera.tbx_rotate_angle_z, null, .1, -no_limit, no_limit)
		
		tab_control_textfield_group()
		draw_textfield_group("frame_editor/camera/rotate/angle", dx, dy, dw, 0.1, 0, 0, snapval, false, true, 2)
		tab_next()
		
		// Distance
		tab_control_dragger()
		draw_dragger("frame_editor/camera/rotate/distance", dx, dy, dragger_width, tl_edit.value[e_value.CAM_ROTATE_DISTANCE], 1, 1, no_limit, 100, 0, tab.camera.tbx_rotate_distance, action_tl_frame_cam_rotate_distance)
		tab_next()
		
		// Look at
		tab_control_switch()
		draw_switch("frame_editor/camera/rotate/look_at_point", dx, dy, tab.camera.look_at_rotate, action_tl_frame_look_at_rotate)
		tab_next()
		
		tab_collapse_end()
	}

	tab_frame_editor_camera_tracking()
	tab_frame_editor_camera_cinematic()
}



// Model tracking is separate from free camera motion and remains off in older projects
function tab_frame_editor_camera_tracking()
{
	var target = camera_tracking_target(tl_edit);
	var linked = target != null;
	tab_control_switch();
	draw_button_collapse("camera/tracking", collapse_map[?"camera/tracking"], null, true, "camera/tracking");
	tab_next();
	if (!collapse_map[?"camera/tracking"]) return 0;
	tab_collapse_start();

	var targetref = tl_edit.value[e_value.LOOK_AT_TARGET];
	var targettext = linked ? target.display_name : text_get("list/none");
	tab_control_menu();
	draw_button_menu("camera/tracking/target", e_menu.TIMELINE, dx, dy, dw, 24, targetref, targettext, action_camera_tracking_target);
	tab_next();
	if (!linked)
		camera_cinematic_caption("camera/tracking/missing");
	else
	{
		tab_control_switch();
		draw_switch("camera/tracking/enabled", dx, dy, tl_edit.value[e_value.CAM_TRACK_ENABLED], action_camera_tracking_enabled);
		tab_next();

		var presets = camera_tracking_presets();
		var names = ["front", "left", "right", "rear", "front_left", "front_right", "rear_left", "rear_right", "top", "low"];
		var cols = dw >= 300 ? 3 : dw >= 185 ? 2 : 1;
		var cell = max(1, floor((dw - (cols - 1) * 4) / cols));
		tab_control(ceil(array_length(presets) / cols) * 36);
		for (var i = 0; i < array_length(presets); i++)
		{
			var az = tl_edit.value[e_value.CAM_TRACK_AZIMUTH];
			var selected = tl_edit.value[e_value.CAM_TRACK_ENABLED] &&
				abs(camera_cinematic_angle(az, presets[i][0], 1) - az) < 0.001 &&
				abs(tl_edit.value[e_value.CAM_TRACK_ELEVATION] - presets[i][1]) < 0.001;
			if (draw_button_label("camera/tracking/" + names[i], dx + (i mod cols) * (cell + 4), dy + floor(i / cols) * 36,
				cell, null, selected ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 4))
				action_camera_tracking_preset(i);
		}
		tab_next();
		tab_control_switch();
		draw_switch("camera/tracking/local", dx, dy, tl_edit.value[e_value.CAM_TRACK_LOCAL], action_camera_tracking_local);
		tab_next();
		tab_control_dragger();
		draw_dragger("camera/tracking/azimuth", dx, dy, dragger_width, tl_edit.value[e_value.CAM_TRACK_AZIMUTH], 0.5, -360, 360, 0, 1, tab.camera.tbx_track_azimuth, action_camera_tracking_azimuth);
		tab_next();
		tab_control_dragger();
		draw_dragger("camera/tracking/elevation", dx, dy, dragger_width, tl_edit.value[e_value.CAM_TRACK_ELEVATION], 0.5, -90, 90, 0, 1, tab.camera.tbx_track_elevation, action_camera_tracking_elevation);
		tab_next();
		tab_control_dragger();
		draw_dragger("camera/tracking/distance", dx, dy, dragger_width, tl_edit.value[e_value.CAM_TRACK_DISTANCE], 1, 1, 100000, 64, 0.1, tab.camera.tbx_track_distance, action_camera_tracking_distance);
		tab_next();
		tab_control_dragger();
		draw_dragger("camera/tracking/height", dx, dy, dragger_width, tl_edit.value[e_value.CAM_TRACK_HEIGHT], 0.5, -100000, 100000, 16, 0.1, tab.camera.tbx_track_height, action_camera_tracking_height);
		tab_next();
		camera_cinematic_caption("camera/tracking/note");
	}
	tab_collapse_end();
}

function action_camera_tracking_target(target)
{
	if (target != null && !camera_tracking_valid_target(tl_edit, target))
	{
		toast_new(e_toast.WARNING, text_get("camera/tracking/invalid"));
		return 0;
	}
	action_tl_frame_look_at_target(target);
}

function action_camera_tracking_preset(preset)
{
	var presets = camera_tracking_presets();
	if (preset < 0 || preset >= array_length(presets) || camera_tracking_target(tl_edit) == null)
		return 0;
	tl_value_set_start(action_camera_tracking_preset, false);
	tl_value_set(e_value.CAM_TRACK_ENABLED, true, false);
	tl_value_set(e_value.CAM_TRACK_AZIMUTH, presets[preset][0], false);
	tl_value_set(e_value.CAM_TRACK_ELEVATION, presets[preset][1], false);
	tl_value_set_done();
}

function action_camera_tracking_enabled(val) { tl_value_set_start(action_camera_tracking_enabled, false); tl_value_set(e_value.CAM_TRACK_ENABLED, val, false); tl_value_set_done(); }
function action_camera_tracking_local(val) { tl_value_set_start(action_camera_tracking_local, false); tl_value_set(e_value.CAM_TRACK_LOCAL, val, false); tl_value_set_done(); }
function action_camera_tracking_azimuth(val, add) { tl_value_set_start(action_camera_tracking_azimuth, true); tl_value_set(e_value.CAM_TRACK_AZIMUTH, val, add); tl_value_set_done(); }
function action_camera_tracking_elevation(val, add) { tl_value_set_start(action_camera_tracking_elevation, true); tl_value_set(e_value.CAM_TRACK_ELEVATION, val, add); tl_value_set_done(); }
function action_camera_tracking_distance(val, add) { tl_value_set_start(action_camera_tracking_distance, true); tl_value_set(e_value.CAM_TRACK_DISTANCE, val, add); tl_value_set_done(); }
function action_camera_tracking_height(val, add) { tl_value_set_start(action_camera_tracking_height, true); tl_value_set(e_value.CAM_TRACK_HEIGHT, val, add); tl_value_set_done(); }
