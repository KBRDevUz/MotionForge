/// @desc Updates the meshes of the shapes in the timeline model.

function tl_update_model_shape(clear = true)
{
	model_part_shape_render_matrix_part = null
	model_part_shape_data_update = true
	model_skin_override_cache = []
	model_skin_override_invalid = []
	model_skin_pose = []
    // The existing buffer cleanup below owns any deformed mesh VBO.
    if (is_cpp() && mesh_motion_is_live(model_mesh_motion_payload))
        motionforge_mesh_live_reset(id)
    model_mesh_motion_active = false
    model_mesh_motion_buffer = null
    model_mesh_motion_source = null
    model_mesh_motion_cache = []
    model_mesh_motion_last = -1
    model_mesh_motion_invalid = false
    model_mesh_motion_status = ""
	model_skin_enabled = false
	model_skin_bones = []
	model_skin_root = null
	model_skin_part_count = 0

	// Clear old alpha arrays
	if (model_shape_alpha_map != null)
		ds_map_clear(model_shape_alpha_map)
	
	// Clear old vertex buffers
	if (model_shape_vbuffer_map != null && ds_map_size(model_shape_vbuffer_map) > 0)
	{
		var key = ds_map_find_first(model_shape_vbuffer_map);
		while (!is_undefined(key))
		{
			if (!instance_exists(key) || key.vbuffer_default != model_shape_vbuffer_map[?key]) // Don't clear live default buffers
				vbuffer_destroy(model_shape_vbuffer_map[?key])
			
			key = ds_map_find_next(model_shape_vbuffer_map, key)
		}
		ds_map_clear(model_shape_vbuffer_map)
	}
	
	bend_rot_last = vec3(value_inherit[e_value.BEND_ANGLE_X],
						 value_inherit[e_value.BEND_ANGLE_Y],
						 value_inherit[e_value.BEND_ANGLE_Z])
	bend_model_part_last = model_part
	bend_style_last = app.project_bend_style
	
	if (model_part = null)
		return 0
	
	if (model_part.has_3d_plane)
	{
		// Create maps for 3D planes
		if (model_shape_alpha_map = null)
			model_shape_alpha_map = ds_int_map_create()
	}
	
	// Create map for shape ID->mesh
	if (model_shape_vbuffer_map = null)
		model_shape_vbuffer_map = ds_int_map_create()
	
	// Get resource
	var res = null;
	if (temp.object_index = obj_template || !temp.has_temp)
		with (temp)
			res = temp_get_model_texobj(other.value_inherit[e_value.TEXTURE_OBJ])
	
	model_part_fill_shape_alpha_map(model_part, model_shape_alpha_map, res, temp.model_texture_name_map, temp.model_shape_texture_name_map)
	model_part_fill_shape_vbuffer_map(model_part, model_shape_vbuffer_map, model_shape_alpha_map, bend_rot_last)
	if (model_part.shape_list != null)
		for (var s = 0; s < ds_list_size(model_part.shape_list); s++)
		{
			var shape = model_part.shape_list[|s];
			if (shape.type = "motionforge_mesh" && array_length(shape.mesh_skin_bones) > 0)
			{
				model_skin_enabled = true
				break
			}
		}
}

