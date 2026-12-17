/// @desc Bake physics to ordinary keyframes as one reversible edit
function action_tl_physics_bake()
{
	if (history_undo || history_redo)
	{
		var hobj = history_data;
		for (var i = 0; i < array_length(hobj.physics_bake_ids); i++)
		{
			with (save_id_find(hobj.physics_bake_ids[i]))
				physics_keyframes_apply(history_undo ? hobj.physics_bake_before[i] : hobj.physics_bake_after[i])
		}
		physics_bake_refresh(timeline_marker)
		return 0
	}

	if (tl_edit = null || !instance_exists(tl_edit))
		return 0
	action_tl_play_break()
	var marker, start, frames, prepared, impactcam;
	marker = timeline_marker
	start = max(0, round(marker))
	frames = round(tl_edit.physics_settings[10])
	physics_bake_refresh(start)
	impactcam = timeline_camera
	prepared = physics_bake_request(frames)
	if (prepared[2] != "")
	{
		physics_bake_refresh(marker)
		toast_new(e_toast.WARNING, prepared[2])
		return 0
	}

	var result = json_load_from_string(motionforge_physics_bake(prepared[0]), null);
	if (!ds_map_valid(result))
	{
		physics_bake_refresh(marker)
		toast_new(e_toast.WARNING, text_get("physics/invalid_result"))
		return 0
	}
	if (!value_get_real(result[?"ok"], false))
	{
		var error = value_get_string(result[?"error"], text_get("physics/invalid_result"));
		ds_map_destroy(result)
		physics_bake_refresh(marker)
		toast_new(e_toast.WARNING, error)
		return 0
	}

	var tracks, metadata, pending, trackindex, failed;
	tracks = result[?"tracks"]
	metadata = prepared[1]
	pending = []
	trackindex = 0
	failed = ""
	if (!ds_list_valid(tracks))
		failed = text_get("physics/invalid_result")

	for (var b = 0; b < array_length(metadata) && failed = ""; b++)
	{
		var entry, tl, offset, pose;
		entry = metadata[b]
		tl = entry[0]
		offset = entry[1]
		pose = entry[2]
		with (tl)
		{
			if (physics_settings[0] = 2)
			{
				if (!physics_static_compatible(pose, start, frames))
					failed = text_get("physics/static_animated")
				continue
			}
			if (trackindex >= ds_list_size(tracks))
			{
				failed = text_get("physics/invalid_result")
				continue
			}

			var track, positions;
			track = tracks[|trackindex]
			positions = track[?"positions"]
			if (track[?"id"] != save_id || !ds_list_valid(positions) || ds_list_size(positions) != frames + 1)
			{
				failed = text_get("physics/invalid_result")
				continue
			}

			app.timeline_marker = start
			keyframe_value_cache_valid = false
			tl_update_values()
			var before, after;
			before = physics_keyframes_capture()
			after = physics_keyframes_bake(before, positions, offset, start, frames)
			if (after = null)
				failed = text_get("physics/position_driver")
			else
				array_add(pending, [ save_id, before, after ])
			trackindex++
		}
	}
	if (failed = "" && trackindex != ds_list_size(tracks))
		failed = text_get("physics/invalid_result")
	// Only add shake to the active, editable root camera. No work-camera mutation.
	var cameraSkipped = false;
	if (failed = "")
	{
		var shake = result[?"cameraShake"];
		if (!ds_list_valid(shake) || ds_list_size(shake) != frames + 1)
			failed = text_get("physics/invalid_result")
		else
		{
			var shaking = false;
			for (var f = 0; f <= frames; f++)
			{
				var sample = shake[|f];
				if (abs(sample[|X]) + abs(sample[|Y]) + abs(sample[|Z]) > 0.00001)
					shaking = true
			}
			if (shaking)
			{
				if (!instance_exists(impactcam) || impactcam.lock || impactcam.parent != app ||
					(array_length(pending) + 1) * (frames + 1) > 4096)
					cameraSkipped = true
				else
				{
					with (impactcam)
					{
						app.timeline_marker = start
						keyframe_value_cache_valid = false
						tl_update_values()
						var cameraBefore = physics_keyframes_capture();
						var cameraAfter = physics_keyframes_bake(cameraBefore, shake, point3D(0), start, frames, true);
						if (cameraAfter = null)
							cameraSkipped = true
						else
							array_add(pending, [save_id, cameraBefore, cameraAfter])
					}
				}
			}
		}
	}
	ds_map_destroy(result)
	physics_bake_refresh(marker)
	if (failed != "")
	{
		toast_new(e_toast.WARNING, failed)
		return 0
	}

	// No history or scene mutation occurs before every output track has been prepared
	var hobj = history_set(action_tl_physics_bake);
	hobj.physics_bake_ids = []
	hobj.physics_bake_before = []
	hobj.physics_bake_after = []
	for (var i = 0; i < array_length(pending); i++)
	{
		var edit = pending[i];
		array_add(hobj.physics_bake_ids, edit[0])
		array_add(hobj.physics_bake_before, edit[1])
		array_add(hobj.physics_bake_after, edit[2])
		with (save_id_find(edit[0]))
			physics_keyframes_apply(edit[2])
	}
	physics_bake_refresh(marker)
	if (cameraSkipped)
		toast_new(e_toast.WARNING, text_get("physics/camera_skipped"))
	else
		toast_new(e_toast.INFO, text_get("physics/bake_complete", string(array_length(pending)), string(frames + 1)))
}

