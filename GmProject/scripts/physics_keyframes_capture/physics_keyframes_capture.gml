/// @desc Capture keyframes with stable references for atomic undo and redo
function physics_keyframes_capture()
{
	var current, entries;
	current = []
	entries = []
	for (var v = 0; v < e_value.amount; v++)
		array_add(current, tl_value_get_save_id(v, value[v]))

	for (var k = 0; k < ds_list_size(keyframe_list); k++)
	{
		var kf, values;
		kf = keyframe_list[|k]
		values = []
		for (var v = 0; v < e_value.amount; v++)
			array_add(values, tl_value_get_save_id(v, kf.value[v]))
		array_add(entries, [ kf.position, kf.selected, values ])
	}
	return [ animated, current, entries ]
}
