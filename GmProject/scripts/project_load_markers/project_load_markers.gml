function project_load_markers(list)
{
	if (!ds_list_valid(list))
		return 0
	
	for (var i = 0; i < ds_list_size(list); i++)
	{
		var markermap = list[|i];
		if (!ds_map_valid(markermap))
			continue
		
		with (new_obj(obj_marker))
		{
			loaded = true
			
			load_id = value_get_string(markermap[?"id"], save_id)
			save_id_map[?load_id] = load_id
			
			pos = value_get_real(markermap[?"position"], 0)
			name = value_get_string(markermap[?"name"], "")
			color = value_get_real(markermap[?"color"], 0)
			shot_camera_id = value_get_string(markermap[?"motionforge_shot_camera"], "")
			shot_length = clamp(round(value_get_real(markermap[?"motionforge_shot_length"], 0)),0,1000000)
		}
	}
}
