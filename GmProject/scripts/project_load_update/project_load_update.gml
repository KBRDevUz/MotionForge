/// @desc Update program after reading a file.

function project_load_update()
{
    // Resolve present assets and consolidate absent external references.
    // Missing character models cannot be reconstructed by an importer.
    var missing_count = 0;
    var missing_names = "";
    var missing_seen = ds_map_create();
    with (obj_resource)
    {
        if (!loaded)
            continue
        if (is_cpp() && filename != "" &&
            (type = e_res_type.MODEL || type = e_res_type.TEXTURE || type = e_res_type.SKIN ||
             type = e_res_type.FONT || (type = e_res_type.SOUND && minecraft_hash = "")) &&
            motionforge_project_resource_path(load_folder, filename, "") = "")
        {
            log("Project resource unavailable (relink in Resources)", filename)
            if (!ds_map_exists(missing_seen, filename))
            {
                missing_seen[?filename] = true
                missing_count++
                if (missing_count <= 8)
                    missing_names += "\n" + filename
            }
            res_update_display_name()
            continue
        }
        res_load()
    }
    ds_map_destroy(missing_seen)
	
	with (mc_res)
		res_update_colors()
	
	if (ds_priority_size(load_queue) > 0)
		load_start(ds_priority_find_max(load_queue), res_load_start)
	
	else if (popup_current != null)
		popup_close()
	
	// Legacy cameras
	if (load_format < e_project.FORMAT_210)
		with (obj_timeline)
			if (loaded && type = e_tl_type.CAMERA && is_array(legacy_camera_effect_available))
				project_load_legacy_camera()
	
	// Update sky
	if (env_loaded)
	{
		env_sky_update_clouds()
		env_ground_update_texture()
		env_ground_update_texture_material()
		env_ground_update_texture_normal()
	}
	
	// Update scenery parts
	with (obj_timeline)
		if (loaded && (part_of != null ||
			(!has_temp && (type = e_tl_type.BLOCK || type = e_tl_type.SPECIAL_BLOCK))))
			tl_update_scenery_part()

	// Update templates and timelines
	with (obj_template)
	{
		if (!loaded)
			continue
		
		temp_update()
		
		if (type = e_temp_type.CHARACTER || type = e_temp_type.EQUIPMENT || type = e_temp_type.SPECIAL_BLOCK || type = e_temp_type.MODEL || type = e_temp_type.MODEL_PART)
		{
			if (load_format >= e_project.FORMAT_110_PRE_1 && !load_update_tree)
				temp_update_model_timeline_parts()
			else
				temp_update_model_timeline_tree()
		}
		
		if (pattern_type != "")
			array_add(pattern_update, id)
		
		temp_update_armor(id)
	}

	tl_update_list()
	
	with (obj_timeline)
	{
		if (!loaded)
			continue

		// Restore model part tool defaults after binding the loaded model
		if (type = e_tl_type.MODEL_PART && part_of != null && model_part != null)
			show_tool_position = model_part.show_position
		
		// Migrate the old Prisma scene generator once. Its keyframes pinned each
		// material to its own bundled texture and disabled ancestor appearance.
		// Keep actual user replacements and subsequent user inheritance choices.
		if (type = e_tl_type.MODEL_PART && !prisma_material_inherit_v2 &&
			model_part != null && temp != null && temp.model_file != null &&
			string_pos("Prisma3D / ", temp.model_file.name) = 1 &&
			string_pos("PrismaNode_", model_part_name) = 1)
		{
			inherit_color = true
			inherit_alpha = true
			inherit_texture = true
			inherit_surface = true
			prisma_material_inherit_v2 = true

			if (model_part.shape_list != null && ds_list_size(model_part.shape_list) = 1)
			{
				var source_shape = model_part.shape_list[|0];
				if (source_shape.type = "motionforge_mesh")
				{
					for (var channel = 0; channel < 2; channel++)
					{
						var vid = (channel = 0 ? e_value.TEXTURE_OBJ : e_value.TEXTURE_NORMAL_OBJ);
						var source_name = (channel = 0 ? source_shape.texture_name : source_shape.texture_normal_name);
						if (source_name = "")
							continue

						var oldres = value_default[vid];
						if (instance_exists(oldres) && oldres.object_index = obj_resource && oldres.type = e_res_type.TEXTURE &&
							filename_name(oldres.filename) = source_name)
							value_default[vid] = null

						oldres = value[vid]
						if (instance_exists(oldres) && oldres.object_index = obj_resource && oldres.type = e_res_type.TEXTURE &&
							filename_name(oldres.filename) = source_name)
							value[vid] = null

						for (var k = 0; k < ds_list_size(keyframe_list); k++)
						{
							var frame = keyframe_list[|k];
							oldres = frame.value[vid]
							if (instance_exists(oldres) && oldres.object_index = obj_resource && oldres.type = e_res_type.TEXTURE &&
								filename_name(oldres.filename) = source_name)
								frame.value[vid] = null
						}
					}
					keyframe_value_cache_valid = false
				}
			}
			update_matrix = true
		}

		// Restore custom depth where legacy timelines used it for transparency
		if (load_format < e_project.FORMAT_210)
		{
			render_depth_custom = (render_depth != 0)
			
			if (!render_depth_custom)
			{
				for (var i = 0; i < ds_list_size(keyframe_list); i++)
				{
					if (keyframe_list[|i].value[e_value.ALPHA] < 1)
					{
						render_depth_custom = true
						break
					}
				}
			}
		}

		// Convert legacy bending
		if (load_format < e_project.FORMAT_113 && model_part != null && model_part.bend_part != null)
		{
			var legacyaxis;
			for (legacyaxis = X; legacyaxis <= Z; legacyaxis++)
				if (model_part.bend_axis[legacyaxis])
					break
			
			for (var i = 0; i < ds_list_size(keyframe_list); i++)
			{
				with (keyframe_list[|i])
				{
					value[e_value.BEND_ANGLE_X + legacyaxis] = value[e_value.BEND_ANGLE_LEGACY]
					value[e_value.BEND_ANGLE_LEGACY] = 0
				}
			}
		}
		
		// Set item slot if item name is set
		if (type = e_tl_type.ITEM)
		{
			for (var i = 0; i < ds_list_size(keyframe_list); i++)
			{
				with (keyframe_list[|i])
				{
					if (value[e_value.ITEM_NAME] != "")
						value[e_value.ITEM_SLOT] = minecraft_assets_texture_picker_slot_find(value[e_value.ITEM_NAME], mc_assets.item_texture_list)
					
					if (value[e_value.ITEM_SLOT] < 0)
						value[e_value.ITEM_SLOT] = minecraft_assets_texture_picker_slot_find(default_item, mc_assets.item_texture_list)
				}
			}
		}
		
		// Update
		tl_update()
		tl_update_values()
		
		// Animate scenery
		if (type = e_tl_type.SCENERY && temp.scenery != null && load_format < e_project.FORMAT_110_PRE_1)
		{
			if (temp.scenery.ready)
				tl_scenery_animate()
			else
				scenery_animate = true
		}
		
		if (pattern_type != "")
			array_add(pattern_update, id)
	}
	
	// Update paths
	with (obj_timeline)
	{
		if (type = e_tl_type.PATH)
			tl_update_path()
	}
	
	with (obj_particle_type)
		if (loaded)
			ptype_update_sprite_vbuffers()
	
	app.update_matrix = true
	tl_update_length()
	tl_update_matrix()
	
	project_update_counts()
	// Resource and model binding can change visibility without changing the playhead.
	render_samples = -1
	render_list_default_update = true
	render_world_changed()
	view_changed()
    if (missing_count > 0)
    {
        message_set_caption("MotionForge - Missing project assets")
        show_message("Some referenced files are absent or cannot be resolved safely. Existing objects were retained; relink missing files in Resources or open a complete archive.\n" + string(missing_count) + " missing references:" + missing_names)
    }
}
