/// @arg name
/// @arg resource

/// @arg [square]

function model_file_load_texture_material(name, res, square = true)
{
	var ext = string_lower(filename_ext(name));
	if (ext != ".png" && ext != ".jpg" && ext != ".jpeg")
		return 0
	
	if (res.model_texture_material_map = null)
		res.model_texture_material_map = ds_map_create()
	else if (!is_undefined(res.model_texture_material_map[?name]))
		return 0
	
	var fn = model_file_texture_source(name, res);
	res.model_texture_material_map[?name] = (square ? texture_create_square(fn) : texture_create(fn))
}
