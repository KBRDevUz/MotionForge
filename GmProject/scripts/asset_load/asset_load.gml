/// @desc Adds a file to the project. A file browser appears if no filename is given.
/// @arg [filename]

function asset_load(fn = "")
{
	if (history_undo)
	{
		with (history_data)
			history_destroy_loaded()
		
		tl_update_length()
		tl_update_list()
		lib_preview.update = true
		res_preview.update = true
		
		return false
	}
	else if (history_redo)
		fn = history_data.filename
	else
	{
		if (fn = "")
			fn = file_dialog_open_asset()
	}
	
	if (fn = "" || !file_exists_lib(fn))
		return false
	
	var ext = string_lower(filename_ext(fn));
	if (ext = ".bbmodel")
	{
		var scenepath = motionforge_blockbench_convert(fn, app.project_tempo);
		if (scenepath = "")
			return false
		if (!file_exists_lib(scenepath))
		{
			message_set_caption("MotionForge - Blockbench")
			show_message(scenepath)
			return false
		}
		fn = scenepath
		ext = ".miobject"
	}
	// Prisma3D preflight must precede the generic ZIP importer
	if (ext = ".prisma" || ext = ".proj" || ext = ".pobject" || ext = ".pclip" || ext = ".zip")
	{
		var report = motionforge_prisma_inspect(fn);
		if (report != "")
		{
			message_set_caption("MotionForge - Prisma3D")
			if (string_pos("Prisma3D native format analysis", report) = 1)
			{
				var importprompt = report + "\n\nImport an editable scene with supported geometry, hierarchy, animation, skinning, cameras, lights and audio? Source files and a detailed conversion report will be preserved.";
				if (ext = ".pclip")
					importprompt += "\n\nThis standalone clip creates editable target folders. It will not automatically bind to an existing model."
				if (question(importprompt))
				{
					var scenepath = motionforge_prisma_convert(fn, app.project_tempo);
					if (scenepath = "")
						return false
					if (!file_exists_lib(scenepath))
					{
						show_message(scenepath)
						return false
					}
					// Continue through the regular asset and history path using the prepared scene
					fn = scenepath
					ext = string_lower(filename_ext(fn))
				}
				else
				{
					if ((ext = ".prisma" || ext = ".zip") && question("Extract the original files and conversion manifest without conversion?"))
					{
						var result = motionforge_prisma_extract(fn);
						if (result != "")
							show_message(result)
					}
					return false
				}
			}
			else
			{
				show_message(report)
				return false
			}
		}
	}
	if (ext = ".zip")
	{
		// Query resource packs without extracting them first
		if (zip_is_resource_pack(fn))
		{
			action_res_pack_load(fn, false)
			return true
		}

		// Unzip and look for valid files
		var validfile = unzip_asset(fn);
		
		if (file_exists_lib(validfile))
		{
			fn = validfile
			ext = filename_ext(fn)
		} 
		else
		{
			// Look for pack
			if (directory_exists_lib(unzip_directory + "assets"))
				action_res_pack_load(fn)
			else
				error("error/open_asset_zip")
			return false
		}
	}
	
	// Check formats
	var legacy = false;
	switch (ext)
	{
		case ".miobject":
		case ".miparticles":
		case ".miproject":
			legacy = false
			break
		
		case ".object":
		case ".particles":
		case ".mproj":
		case ".mani":
			legacy = true
			break
		
		case ".miframes":
		case ".keyframes":
			log("Opening keyframes", fn)
			action_tl_keyframes_load(fn)
			return true
		
		case ".schematic":
		case ".schem":
		case ".nbt":
		case ".litematic":
		case ".blocks":
			log("Opening scenery", fn)
			action_lib_scenery_load(fn)
			return true
		
		case ".mimodel":
		case ".json":
			log("Opening model", fn)
			action_res_model_load(fn)
			return true
		
		case ".mp3":
		case ".wav":
		case ".ogg":
		case ".flac":
		case ".wma":
		case ".m4a":
			log("Opening audio", fn)
			action_res_sound_load(fn)
			return true
		
		case ".ttf":
			log("Adding font", fn)
			action_res_font_load(fn)
			return true
		
		case ".png":
		case ".jpg":
		case ".jpeg":
		case ".dat":
			log("Opening image", fn)
			ds_list_add(popup_import_image.filenames, fn)
			popup_import_image_show(popup_import_image.filenames[|0])
			return true
	}
	
	var hobj = null;
	if (!history_redo)
		hobj = history_set(asset_load)
	
	// Post 1.1.0 (JSON)
	var rootmap;
	if (!legacy)
	{
		log("Opening asset", fn)
		rootmap = project_load_start(fn)
		if (rootmap = null)
			return false
	}
	
	// Pre 1.1.0 (buffer)
	else
	{
		log("Opening legacy asset", fn)
		if (!project_load_legacy_start(fn))
			return false
	}
	
	project_reset_loaded()
	project_update_counts()
	
	save_folder = project_folder
	load_folder = filename_dir(fn)
	log("save_folder", save_folder)
	log("load_folder", load_folder)
	
	switch (ext)
	{
		// Object
		case ".miproject":
		case ".miobject":
		{
			project_load_objects(rootmap)
			project_load_find_save_ids()
			project_load_update()
			break
		}
		case ".object":
		{
			project_load_legacy_objects()
			project_load_find_save_ids()
			project_load_update()
			buffer_delete(buffer_current)
			break
		}
		
		// Particle spawner
		case ".miparticles":
		{
			var temp = new_obj(obj_template);
			with (temp)
			{
				loaded = true
				load_id = save_id
				save_id_map[?load_id] = load_id
				type = e_temp_type.PARTICLE_SPAWNER
				
				project_load_particles(rootmap[?"particles"])
				temp_add_lists()
			}
			
			project_load_objects(rootmap)
			project_load_find_save_ids()
			
			with (temp)
				with (temp_animate())
					loaded = true
			
			project_load_update()
			break
		}
		case ".particles":
		{
			var temp = new_obj(obj_template);
			with (temp)
			{
				loaded = true
				load_id = save_id
				save_id_map[?load_id] = load_id
				type = e_temp_type.PARTICLE_SPAWNER
				
				project_load_legacy_particles()
				temp_add_lists()
			}
			
			project_load_legacy_objects()
			project_load_find_save_ids()
			
			with (temp)
				with (temp_animate())
					loaded = true
			
			project_load_update()
			buffer_delete(buffer_current)
			break
		}
		
		// Legacy project
		case ".mproj":
		{
			with (new_obj(obj_data))
			{
				project_load_legacy_project()
				instance_destroy()
			}
			
			project_load_legacy_objects()
			project_load_find_save_ids()
			project_load_update()
			buffer_delete(buffer_current)
			break
		}
		
		case ".mani":
		{
			project_load_legacy_beta(false)
			project_load_find_save_ids()
			project_load_update()
			buffer_delete(buffer_current)
			break
		}
	}
	
	// Mark for undo
	with (hobj)
	{
		filename = fn
		history_save_loaded()
	}
	
	project_reset_loaded()
	
	log("Asset loaded")
	
	return true
}
