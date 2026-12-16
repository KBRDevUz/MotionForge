/// @arg name
/// @arg resource

/// @arg [square]

function model_file_load_texture(name, res, square = true)
{
	var ext = string_lower(filename_ext(name));
	if (ext != ".png" && ext != ".jpg" && ext != ".jpeg")
		return 0
	
	if (res.model_texture_map = null)
		res.model_texture_map = ds_map_create()
	else if (!is_undefined(res.model_texture_map[?name]))
		return 0
	
	var fn = model_file_texture_source(name, res);
	res.model_texture_map[?name] = (square ? texture_create_square(fn) : texture_create(fn))
}


// Texture references inside a nested .mimodel are relative to that model first,
// then to its project. Keep the original key so imported UV/material links survive.
function model_file_texture_source(name, res)
{
	if (is_cpp())
	{
		var resolved = motionforge_project_resource_path(load_folder, name, filename_dir(res.filename));
		if (resolved != "")
			return load_folder + "/" + resolved
		// A verified miss must not fall back to a path that can escape the project.
		return ""
	}
	return load_folder + "/" + name
}
