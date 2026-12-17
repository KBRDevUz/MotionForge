/// @desc Checks whether the format is correct.
/// @arg filename

function project_load_start(fn)
{
	// Decode JSON
	var map = json_load(fn);
	if (!ds_map_valid(map))
	{
		log("Could not parse JSON file", fn)
		error("error/file_corrupted")
		return null
	}
	
	// File format
	if (!is_real(map[?"format"]))
	{
		log("Missing parameter \"format\"")
		error("error/file_corrupted")
		ds_map_destroy(map)
		return null
	}
	
	load_format = map[?"format"]
	
	// Identified Vexel 1.3.2 uses the pre-2.1 continuation dialect, not native format 46.
	// Validate its actual tables and hierarchy before allowing any scene reset.
	if (load_format = 46 && is_cpp() && map[?"created_in"] = "Mine-imator Vexel Build v1.3.2")
	{
		var issue = motionforge_vexel_validate(fn);
		if (issue != "")
		{
			message_set_caption("MotionForge - Vexel compatibility")
			show_message(issue)
			ds_map_destroy(map)
			return null
		}
		load_format = e_project.FORMAT_CTB_106
		var tracks = map[?"timelines"];
		for (var i = 0; i < ds_list_size(tracks); i++)
		{
			var trackmap = tracks[|i];
			var keys = trackmap[?"keyframes"];
			if (!ds_map_exists(trackmap, "animated"))
				trackmap[?"animated"] = ds_map_size(keys) > 0
			if (!ds_map_exists(trackmap, "has_temp"))
				trackmap[?"has_temp"] = trackmap[?"temp"] != "null"
		}
		log("Vexel project compatibility adapter", load_format)
	}

	// Check format too new
	if (load_format > project_format)
	{
		log("Too new project, format", load_format)
		error("error/open_project_newer")
		ds_map_destroy(map)
		return null
	}
	
	// Check format too old
	else if (load_format < e_project.FORMAT_110_PRE_1)
	{
		log("Invalid format", load_format)
		error("error/file_corrupted")
		ds_map_destroy(map)
		return null
	}
	
	log("load_format", load_format)
	
	return map
}
