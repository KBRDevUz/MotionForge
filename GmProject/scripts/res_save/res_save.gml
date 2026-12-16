/// @desc Copies the file into the project directory.

function res_save()
{
	// Reject unresolved external or escaping names before any copy or pack operation.
	var normalized = string_replace_all(filename, "\\", "/");
	if (string_pos("/../", "/" + normalized + "/") > 0 || string_pos(":", normalized) > 0 || string_copy(normalized, 1, 1) = "/")
		return 0
	var fn, newfn, packfn;
	fn = load_folder + "/" + filename
	newfn = save_folder + "/" + filename
	if (is_cpp() && type != e_res_type.FROM_WORLD && type != e_res_type.PACK_UNZIPPED && file_exists_lib(fn) && motionforge_project_resource_path(load_folder, filename, "") = "")
		return 0

	if (type = e_res_type.PACK || type = e_res_type.PACK_UNZIPPED)
	{
		if (!file_exists_lib(fn))
			fn = packs_directory_get() + filename

		directory_create_lib(packs_directory_get())
		
		packfn = packs_directory_get() + filename
		if (fn != packfn && !file_copy_lib(fn, packfn))
			return 0

		if (file_get_size(fn) > pack_copy_threshold)
		{
			// Remove a stale project copy after preserving the replacement in Packs/
			if (fn != newfn && file_exists_lib(newfn))
				file_delete_lib(newfn)

			return 0
		}
	}

	if (fn != newfn)
	{
		// Imported Prisma archives can preserve sounds in content/ subfolders.
		// Create the destination parents before copying linked native resources.
		var relative = string_replace_all(filename, "\\", "/");
		if (string_pos("/../", "/" + relative + "/") = 0 && string_pos(":", relative) = 0 &&
			string_copy(relative, 1, 1) != "/")
		{
			var subdir = filename_dir(relative);
			if (subdir != "")
				directory_create_lib(save_folder + "/" + subdir)
			file_copy_lib(fn, newfn)
		}
	}
	
	// Save model's own textures
	if (type = e_res_type.MODEL)
	{
		var name, key;
		name = filename_new_ext(filename, "")
		
		if (model_texture_map != null)
		{
			key = ds_map_find_first(model_texture_map)
			while (!is_undefined(key))
			{
				if (model_texture_map[?key] != null)
					res_save_model_texture(name, key, model_texture_map[?key])

				key = ds_map_find_next(model_texture_map, key)
			}
		}
		
		if (model_texture_material_map != null)
		{
			key = ds_map_find_first(model_texture_material_map)
			while (!is_undefined(key))
			{
				if (model_texture_material_map[?key] != null)
					res_save_model_texture(name, key, model_texture_material_map[?key])

				key = ds_map_find_next(model_texture_material_map, key)
			}
		}
		
		if (model_texture_normal_map != null)
		{
			key = ds_map_find_first(model_texture_normal_map)
			while (!is_undefined(key))
			{
				if (model_texture_normal_map[?key] != null)
					res_save_model_texture(name, key, model_texture_normal_map[?key])

				key = ds_map_find_next(model_texture_normal_map, key)
			}
		}
	}
}

// Keep nested model-relative textures at their original project-relative paths.
// Exporting under the raw JSON key can overwrite a different model's texture.
function res_save_model_texture(modelname, key, tex)
{
	if (is_cpp() && model_format = e_model_format.MIMODEL)
	{
		var relative = motionforge_project_resource_path(load_folder, key, filename_dir(filename));
		if (relative = "")
		{
			log("Model texture not copied (unresolved)", key)
			return 0
		}
		if (load_folder = save_folder)
			return 1
		var subdir = filename_dir(relative);
		if (subdir != "")
			directory_create_lib(save_folder + "/" + subdir)
		return file_copy_lib(load_folder + "/" + relative, save_folder + "/" + relative)
	}
	var relative = (model_format = e_model_format.BLOCK) ? modelname + "/" + key + ".png" : key;
	relative = string_replace_all(relative, "\\", "/")
	if (string_pos("/../", "/" + relative + "/") > 0 || string_pos(":", relative) > 0 || string_copy(relative, 1, 1) = "/")
		return 0
	directory_create_lib(save_folder + "/" + filename_dir(relative))
	texture_export(tex, save_folder + "/" + relative)
}
