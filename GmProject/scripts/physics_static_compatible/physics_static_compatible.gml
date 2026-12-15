/// @desc Static colliders must stay still throughout the bake interval
function physics_static_compatible(pose, start, frames)
{
	var times = [];
	for (var f = 0; f <= frames; f++)
		array_add(times, start + f)
	for (var k = 0; k < ds_list_size(keyframe_list); k++)
	{
		var pos = keyframe_list[|k].position;
		if (pos > start && pos < start + frames)
			array_add(times, pos)
	}
	for (var t = 0; t < array_length(times); t++)
	{
		app.timeline_marker = times[t]
		keyframe_value_cache_valid = false
		tl_update_values()
		if (!physics_values_compatible())
			return false
		if (value[e_value.ROT_TARGET] != null || value[e_value.LOOK_AT_TARGET] != null ||
			value[e_value.SCALE_TARGET] != null || (value[e_value.MODIFIER_SHAKE] && value[e_value.MODIFIER_SHAKE_ROTATION]))
			return false
		var current = physics_pose_values();
		for (var v = 0; v < 9; v++)
			if (abs(current[v] - pose[v]) > 0.0000001)
				return false
	}
	return true
}
