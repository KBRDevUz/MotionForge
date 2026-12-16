/// @arg textureobject
/// @arg part

function temp_get_model_tex_material_preview(texobj, part)
{
	if (texobj = null)
		return null
	
	if (object_index != obj_timeline && model != null && model.model_format = e_model_format.BLOCK) // Not scenery timeline and model is a .json
		return texobj.block_preview_texture
	
	// Native texture resources and shape-bound Prisma material defaults are selectable.
	if (texobj.type = e_res_type.TEXTURE)
		return texobj.texture

	if (part != null && part.object_index = obj_model_part && part.shape_list != null &&
		ds_list_size(part.shape_list) = 1)
	{
		var shape = part.shape_list[|0];
		if (shape.type = "motionforge_mesh" && shape.texture_material_name != "")
			with (texobj)
				return res_get_model_texture_material(shape.texture_material_name)
	}

	with (texobj)
		return res_get_model_texture_material(model_part_get_texture_material_name(part, other.model_texture_material_name_map))
}
