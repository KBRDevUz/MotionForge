/// @desc Evaluate untouched source channels, then replace only the baked translation
function physics_bake_record(time, start, positions, offset, selected, additive = false)
{
	app.timeline_marker = time
	keyframe_value_cache_valid = false
	tl_update_values()
	if (!physics_values_compatible())
		return null
	var values = [];
	for (var v = 0; v < e_value.amount; v++)
		array_add(values, tl_value_get_save_id(v, value[v]))
	var position = point3D_add(physics_sample_position(positions, time - start), offset);
	if (additive)
		position = point3D_add(position, point3D(value[e_value.POS_X], value[e_value.POS_Y], value[e_value.POS_Z]))
	values[e_value.POS_X] = position[X]
	values[e_value.POS_Y] = position[Y]
	values[e_value.POS_Z] = position[Z]
	values[e_value.TRANSITION] = "linear"
	return [ time, selected, values ]
}

