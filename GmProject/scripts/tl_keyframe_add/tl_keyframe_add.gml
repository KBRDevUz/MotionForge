/// @desc Adds a new keyframe (or existing, if submitted) to the timeline.
/// @arg position
/// @arg [keyframe]

function tl_keyframe_add(pos, kf = null)
{
	keyframe_value_cache_valid = false

	var i;

	// Preserve sorted real-valued keys. On a collision, advance by one
	// normal editor frame, then continue past all intermediate subframes.
	for (i = 0; i < ds_list_size(keyframe_list); i++)
	{
		var existing = keyframe_list[|i].position;
		if (existing = pos)
			pos++
		else if (existing > pos)
			break
	}

	app.timeline_length = max(app.timeline_length, pos)
	
	// Set new keyframe
	if (kf < 0)
	{
		kf = new_obj(obj_keyframe)
		kf.selected = false
		
		// Get current parameters
		for (var v = 0; v < e_value.amount; v++)
			kf.value[v] = value[v] 
		
	}
	
	kf.position = pos
	kf.timeline = id
	kf.sound_play_index = null
	
	ds_list_insert(keyframe_list, i, kf)
	
	keyframe_next = keyframe_current
	keyframe_current = kf
	
	return kf
}
