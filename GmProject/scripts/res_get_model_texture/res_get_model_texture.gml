/// @desc Returns the model texture with the given name from a skin or texture pack.

function res_get_model_texture(name)
{
	if (!ready)
		return null
	
	// Prisma converted materials reference native texture resources, not skin resources.
	if (type = e_res_type.TEXTURE)
		return texture
	
	if (model_texture_map != null)
	{
		var tex = ds_map_find_value(model_texture_map, name);
		return is_undefined(tex) ? null : tex
	}
	else
		return model_texture
}
