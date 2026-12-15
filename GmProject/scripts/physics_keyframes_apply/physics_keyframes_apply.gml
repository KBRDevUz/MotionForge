/// @desc Restore a complete timeline snapshot without shifting duplicate positions
function physics_keyframes_apply(state)
{
	keyframe_prev = null
	keyframe_current = null
	keyframe_next = null
	keyframe_select = null
	keyframe_select_amount = 0
	keyframe_value_cache_valid = false
	while (ds_list_size(keyframe_list) > 0)
		with (keyframe_list[|ds_list_size(keyframe_list) - 1])
			instance_destroy()

	animated = state[0]
	var current = state[1];
	for (var v = 0; v < e_value.amount; v++)
		value[v] = tl_value_find_save_id(v, null, current[v])

	var entries = state[2];
	for (var i = 0; i < array_length(entries); i++)
	{
		var record, values, kf;
		record = entries[i]
		values = record[2]
		kf = new_obj(obj_keyframe)
		kf.position = record[0]
		kf.timeline = id
		kf.selected = false
		kf.sound_play_index = null
		for (var v = 0; v < e_value.amount; v++)
			kf.value[v] = tl_value_find_save_id(v, null, values[v])
		ds_list_add(keyframe_list, kf)
		if (record[1])
			tl_keyframe_select(kf)
	}
	tl_update_recursive_select()
	update_matrix = true
}
