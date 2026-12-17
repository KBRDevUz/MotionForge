/// @desc Explain why a move cannot be inserted without replacing existing animation
function camera_cinematic_preset_status(tl, preset, start, frames)
{
	if (tl == null || !instance_exists(tl) || tl.type != e_tl_type.CAMERA)
		return "camera/cinematic/unavailable";
	if (frames < 1 || frames > 3600)
		return "camera/cinematic/frame_limit";
	if (tl.value[e_value.CAM_TRACK_ENABLED] && camera_tracking_target(tl) != null)
		return "camera/tracking/free_move";
	if (tl.value[e_value.CAM_ROTATE] || tl.value[e_value.POS_TARGET] != null || tl.value[e_value.ROT_TARGET] != null)
		return "camera/cinematic/constraints";
	if (preset == 7 && (tl.value[e_value.PATH_OBJ] == null || !instance_exists(tl.value[e_value.PATH_OBJ])))
		return "camera/cinematic/path_missing";
	if (preset != 7 && tl.value[e_value.PATH_OBJ] != null)
		return "camera/cinematic/has_path";
	for (var index = 0; index < ds_list_size(tl.keyframe_list); index++)
	{
		var position = tl.keyframe_list[|index].position;
		if (position >= start && position <= start + frames)
			return "camera/cinematic/occupied";
	}
	return "";
}

/// @desc Store camera animation and stable object references for one undo operation
function camera_cinematic_snapshot(tl)
{
	var values = [];
	var defaults = [];
	var positions = [];
	var keys = [];
	var selected = [];
	for (var channel = 0; channel < e_value.amount; channel++)
	{
		values[channel] = tl_value_get_save_id(channel, tl.value[channel]);
		defaults[channel] = tl_value_get_save_id(channel, tl.value_default[channel]);
	}
	for (var index = 0; index < ds_list_size(tl.keyframe_list); index++)
	{
		var keyframe = tl.keyframe_list[|index];
		var channels = [];
		for (var channel = 0; channel < e_value.amount; channel++)
			channels[channel] = tl_value_get_save_id(channel, keyframe.value[channel]);
		positions[index] = keyframe.position;
		keys[index] = channels;
		selected[index] = keyframe.selected;
	}
	return [values, defaults, tl.animated, positions, keys, selected];
}

/// @desc Restore a camera in place so children and references keep the same instance
function camera_cinematic_restore(tl, snapshot)
{
	var values = snapshot[0];
	var defaults = snapshot[1];
	var positions = snapshot[3];
	var keys = snapshot[4];
	var selectedkeys = snapshot[5];
	with (tl)
	{
		keyframe_current = null;
		keyframe_next = null;
		keyframe_prev = null;
		keyframe_select = null;
		keyframe_select_amount = 0;
		while (ds_list_size(keyframe_list) > 0)
			with (keyframe_list[|0])
				instance_destroy();
		for (var channel = 0; channel < e_value.amount; channel++)
		{
			value[channel] = tl_value_find_save_id(channel, null, values[channel]);
			value_default[channel] = tl_value_find_save_id(channel, null, defaults[channel]);
		}
		animated = snapshot[2];
		for (var index = 0; index < array_length(positions); index++)
		{
			var channels = keys[index];
			var keyframe = new_obj(obj_keyframe);
			keyframe.position = positions[index];
			keyframe.timeline = id;
			keyframe.selected = false;
			keyframe.created = false;
			keyframe.edit = false;
			keyframe.sound_play_index = null;
			for (var channel = 0; channel < e_value.amount; channel++)
				keyframe.value[channel] = tl_value_find_save_id(channel, null, channels[channel]);
			ds_list_add(keyframe_list, keyframe);
			if (selectedkeys[index])
				tl_keyframe_select(keyframe);
		}
		tl_update_recursive_select();
		keyframe_value_cache_valid = false;
		update_matrix = true;
		tl_update_values();
	}
}

/// @desc Insert an editable move into an empty time interval on the active camera
function action_camera_cinematic_apply()
{
	var cam;
	if (history_undo || history_redo)
	{
		cam = save_id_find(history_data.cinematic_camera_save_id);
		if (cam == null || !instance_exists(cam))
			return 0;
		camera_cinematic_restore(cam, history_undo ? history_data.cinematic_before : history_data.cinematic_after);
	}
	else
	{
		cam = tl_edit;
		var settings = app.frame_editor.camera;
		var preset = settings.cinematic_preset;
		var start = max(0, round(app.timeline_marker));
		var frames = max(1, round(settings.cinematic_duration * max(0.0001, app.project_tempo)));
		if (camera_cinematic_preset_status(cam, preset, start, frames) != "")
			return 0;
		action_tl_play_break();
		var hobj = history_set(action_camera_cinematic_apply);
		hobj.cinematic_camera_save_id = save_id_get(cam);
		hobj.cinematic_before = camera_cinematic_snapshot(cam);
		var distance = clamp(settings.cinematic_distance, 0.01, 100000);
		var initial = array_copy_1d(cam.value);
		var position = vec3(initial[e_value.POS_X], initial[e_value.POS_Y], initial[e_value.POS_Z]);
		var rotation = vec3(initial[e_value.ROT_X], initial[e_value.ROT_Y], initial[e_value.ROT_Z]);
		var pathend = initial[e_value.PATH_OFFSET] + distance;
		if (preset == 7 && !initial[e_value.PATH_OBJ].path_closed)
			pathend = min(pathend, initial[e_value.PATH_OBJ].path_length);
		with (cam)
		{
			for (var frame = 0; frame <= frames; frame++)
			{
				var progress = frame / frames;
				var keyframe = tl_keyframe_add(start + frame);
				for (var channel = 0; channel < e_value.amount; channel++)
					keyframe.value[channel] = initial[channel];
				keyframe.value[e_value.TRANSITION] = "linear";
				if (preset == 7)
				{
					var eased = progress * progress * (3 - 2 * progress);
					keyframe.value[e_value.PATH_OFFSET] = lerp(initial[e_value.PATH_OFFSET], pathend, eased);
				}
				else
				{
					var sample = camera_cinematic_move(position, rotation, preset, distance, progress);
					var sampleposition = sample[0];
					var samplerotation = sample[1];
					for (var axis = X; axis <= Z; axis++)
					{
						keyframe.value[e_value.POS_X + axis] = sampleposition[axis];
						keyframe.value[e_value.ROT_X + axis] = samplerotation[axis];
					}
				}
			}
			animated = true;
			keyframe_value_cache_valid = false;
			update_matrix = true;
			tl_update_values();
		}
		hobj.cinematic_after = camera_cinematic_snapshot(cam);
	}
	tl_update_matrix();
	tl_update_matrix(true);
	tl_update_length();
	if (setting_timeline_hide_nonanimated)
		tl_update_list();
	app_update_tl_edit();
	project_update_counts();
}
