function tab_frame_editor_material()
{
	if (tl_edit.value_type[e_value_type.MATERIAL_SURFACE])
    {
        if (is_cpp())
        {
            tab_control_button_label()
            if (draw_button_label("material/studio", dx, dy, dw, icons.SLIDERS, e_button.FILLED, null, e_anchor.LEFT, tl_edit_amount != 1 || tl_edit.lock, 8, "Material Studio"))
                action_material_studio()
            tab_next()
        }
        draw_material_presets()
    }
	// Texture
	tab_frame_editor_texture()
	
	// Opacity
	tab_control_meter()
	draw_meter("frame_editor/opacity", dx, dy, dw, round(tl_edit.value[e_value.ALPHA] * 100), 0, 100, 100, 1, tab.material.tbx_alpha, action_tl_frame_alpha, "frame_editor/opacity_tip")
	tab_next()
	
	// Emissive
	if (tl_edit.value_type[e_value_type.MATERIAL_SURFACE])
	{
		tab_control_dragger()
		draw_dragger("frame_editor/emissive", dx, dy, dragger_width, round(tl_edit.value[e_value.EMISSIVE] * 100), .1, 0, no_limit, 0, 1, tab.material.tbx_emissive, action_tl_frame_emissive, null, true, false, "frame_editor/emissive_tip")
		tab_next()
	}

	// Color properties
	if (tl_edit.value_type[e_value_type.MATERIAL_COLOR])
		tab_frame_editor_color(tab.material.tbx_mix_percent)
	
	// Imported Prisma3D mesh materials must remain editable in normal mode.
	// Their roughness/metallic/normal settings are otherwise hidden behind
	// Advanced mode, making an imported material appear read-only.
	var prisma_material = (tl_edit.temp != null && tl_edit.temp.model_file != null &&
		(string_pos("Prisma3D / ", tl_edit.temp.model_file.name) = 1 ||
		string_pos("OBJ / ", tl_edit.temp.model_file.name) = 1 ||
		string_pos("GLB / ", tl_edit.temp.model_file.name) = 1));
	if (tl_edit.type = e_tl_type.MODEL_PART && tl_edit.model_part != null &&
		tl_edit.model_part.shape_list != null)
	{
		for (var shapeindex = 0; shapeindex < ds_list_size(tl_edit.model_part.shape_list); shapeindex++)
		{
			var importedshape = tl_edit.model_part.shape_list[|shapeindex];
			if (importedshape.type = "motionforge_mesh")
			{
				prisma_material = true
				break
			}
		}
	}

	// General-purpose UI still follows Advanced mode; Prisma materials show
	// their own surface controls without changing global user preferences.
	if (!setting_advanced_mode && !prisma_material && !tl_edit.value_type[e_value_type.MATERIAL_SURFACE])
		return 0
	
	// Surface properties
	if (tl_edit.value_type[e_value_type.MATERIAL_SURFACE])
	{
		tab_control_switch()
		draw_button_collapse("frame_editor/material_surface", collapse_map[?"frame_editor/material_surface"], null, true, "frame_editor/surface")
		tab_next()
	
		if (collapse_map[?"frame_editor/material_surface"])
		{
			tab_collapse_start()
		
			// Material texture
			tab_frame_editor_texture_material()
		
			// Normal texture
			if (project_render_material_maps || prisma_material || tl_edit.value_type[e_value_type.MATERIAL_TEXTURE])
				tab_frame_editor_texture_normal()
		
			tab_collapse_end()
		}
	}
	
	// Subsurface properties
	if (tl_edit.value_type[e_value_type.MATERIAL_SUBSURFACE])
	{
		tab_control_switch()
		draw_button_collapse("frame_editor/material_subsurface", collapse_map[?"frame_editor/material_subsurface"], null, true, "frame_editor/subsurface")
		tab_next()
	
		if (collapse_map[?"frame_editor/material_subsurface"])
		{
			tab_collapse_start()
			
			// Subsurface radius
			tab_control_dragger()
			draw_dragger("frame_editor/subsurface/radius", dx, dy, dragger_width, tl_edit.value[e_value.SUBSURFACE], .1, 0, no_limit, 0, 0.01, tab.material.tbx_subsurface, action_tl_frame_subsurface)
			tab_next()
			
			// Subsurface RGB radius
			textfield_group_add("frame_editor/subsurface/radius/red", round(tl_edit.value[e_value.SUBSURFACE_RADIUS_RED] * 100), 100, action_tl_frame_subsurface_red, X, tab.material.tbx_subsurface_radius[X])
			textfield_group_add("frame_editor/subsurface/radius/green", round(tl_edit.value[e_value.SUBSURFACE_RADIUS_GREEN] * 100), 100, action_tl_frame_subsurface_green, X, tab.material.tbx_subsurface_radius[Y])
			textfield_group_add("frame_editor/subsurface/radius/blue", round(tl_edit.value[e_value.SUBSURFACE_RADIUS_BLUE] * 100), 100, action_tl_frame_subsurface_blue, X, tab.material.tbx_subsurface_radius[Z])
			
			tab_control_textfield_group()
			draw_textfield_group("frame_editor/subsurface/radius/rgb", dx, dy, dw, 1, 0, 100, .1, false, true, 3)
			tab_next()
	
			// Subsurface color
			tab_control_color()
			draw_button_color("frame_editor/subsurface/color", dx, dy, dw, tl_edit.value[e_value.SUBSURFACE_COLOR], c_white, false, action_tl_frame_subsurface_color)
			tab_next()
		
			tab_collapse_end()
		}
	}
	
	// Wind influence
	if (type_has_wind(tl_edit.type) && (tl_edit.wind || tl_edit.wind_terrain))
	{
		tab_control_meter()
		draw_meter("frame_editor/wind_influence", dx, dy, dw, round(tl_edit.value[e_value.WIND_INFLUENCE] * 100), 0, 100, 100, 1, tab.material.tbx_wind_influence, action_tl_frame_wind_influence)
		tab_next()
	}
}


// Surface presets apply native material values without clearing diffuse, normal or PBR texture references.
function draw_material_presets()
{
    var names = ["Matte", "Glass", "Metal", "Ceramic", "Plastic", "Emissive"];
    var presets = material_preset_values();
    var cols = dw >= 285 ? 3 : dw >= 180 ? 2 : 1;
    var cell = floor((dw - (cols - 1) * 6) / cols);
    tab_control(ceil(6 / cols) * 40)
    for (var i = 0; i < 6; i++)
    {
        var values = presets[i];
        var selected = abs(tl_edit.value[e_value.ALPHA] - values[0]) < .001 &&
            abs(tl_edit.value[e_value.ROUGHNESS] - values[1]) < .001 &&
            abs(tl_edit.value[e_value.METALLIC] - values[2]) < .001 &&
            abs(tl_edit.value[e_value.EMISSIVE] - values[3]) < .001;
        if (draw_button_label("material/preset/" + string(i), dx + (i mod cols) * (cell + 6), dy + floor(i / cols) * 40, cell, null, selected ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 5, names[i]))
            action_material_preset(i)
    }
    tab_next()
}

function material_preset_values()
{
    return [[1,.86,0,0], [.26,.06,0,0], [1,.16,.95,0], [1,.24,0,0], [1,.36,0,0], [1,.48,0,1]]
}
function action_material_preset(preset)
{
    // Alpha, roughness, metallic, emissive. Diffuse/normal/material textures remain assigned.
    var material = material_preset_values();
    if (preset < 0 || preset >= array_length(material)) return 0;
    var values = material[preset];
    tl_value_set_start(action_material_preset, false)
    tl_value_set(e_value.ALPHA, values[0], false)
    tl_value_set(e_value.ROUGHNESS, values[1], false)
    tl_value_set(e_value.METALLIC, values[2], false)
    tl_value_set(e_value.EMISSIVE, values[3], false)
    tl_value_set_done()
}



// Only explicit image resources are portable. Built-in model/pack textures stay assigned.
function material_studio_texture_path(vid)
{
    var res = tl_edit.value[vid];
    if (instance_exists(res) && res.object_index = obj_resource && res.type = e_res_type.TEXTURE && res.ready)
    {
        var fn = project_folder + "/" + res.filename;
        if (file_exists_lib(fn)) return fn;
    }
    return ""
}

function action_material_studio()
{
    if (!is_cpp() || tl_edit = null || tl_edit_amount != 1 || tl_edit.lock || !tl_edit.value_type[e_value_type.MATERIAL_SURFACE])
        return 0
    var maps = tl_edit.value_type[e_value_type.MATERIAL_TEXTURE];
    var colors = tl_edit.value_type[e_value_type.MATERIAL_COLOR];
    var format = e_material.FORMAT_LABPBR;
    var packed = tl_edit.value[e_value.TEXTURE_MATERIAL_OBJ];
    if (maps && instance_exists(packed) && packed.object_index = obj_resource)
        format = packed.material_format
    var data = motionforge_material_studio(tl_edit.value[e_value.ALPHA], tl_edit.value[e_value.ROUGHNESS],
        tl_edit.value[e_value.METALLIC], tl_edit.value[e_value.EMISSIVE], tl_edit.value[e_value.RGB_MUL], format,
        maps ? material_studio_texture_path(e_value.TEXTURE_OBJ) : "",
        maps ? material_studio_texture_path(e_value.TEXTURE_MATERIAL_OBJ) : "",
        maps ? material_studio_texture_path(e_value.TEXTURE_NORMAL_OBJ) : "", maps, colors, data_directory + "Render/FrozenGlass.png");
    if (data = "") return 0;
    var fields = json_decode(data);
    if (!ds_map_valid(fields))
    {
        motionforge_material_studio_finish()
        return 0
    }
    var paths = [fields[?"base"], fields[?"packed"], fields[?"normal"]];
    var ids = [e_value.TEXTURE_OBJ,e_value.TEXTURE_MATERIAL_OBJ,e_value.TEXTURE_NORMAL_OBJ];
    var imported = [null,null,null];
    var valid = true;
    if (maps)
    {
        // Validate the staging files before touching scene or history
        for (var i = 0; i < 3; i++)
            if (paths[i] != "" && paths[i] != "-" && !file_exists_lib(paths[i])) valid = false;
        if (valid && (paths[0] != "" || paths[1] != "" || paths[2] != ""))
            valid = project_ensure_workspace()
        for (var i = 0; valid && i < 3; i++)
        {
            if (paths[i] = "" || paths[i] = "-") continue;
            var destination = project_folder + "/" + filename_name(paths[i]);
            if (file_exists_lib(destination) || !file_copy_lib(paths[i], destination))
            {
                valid = false
                break
            }
            imported[i] = action_res_image_load(destination, e_res_type.TEXTURE)
            if (!instance_exists(imported[i]) || !imported[i].ready || imported[i].texture = null ||
                !file_exists_lib(project_folder + "/" + imported[i].filename))
                valid = false
        }
        if (valid && instance_exists(imported[1]) && imported[1].material_format != fields[?"format"])
        {
            var oldresource = res_edit;
            res_edit = imported[1]
            action_res_material_format(fields[?"format"])
            res_edit = oldresource
        }
    }
    if (valid)
    {
        tl_value_set_start(action_material_studio, false)
        tl_value_set(e_value.ALPHA, fields[?"alpha"], false)
        tl_value_set(e_value.ROUGHNESS, fields[?"roughness"], false)
        tl_value_set(e_value.METALLIC, fields[?"metallic"], false)
        tl_value_set(e_value.EMISSIVE, fields[?"emission"], false)
        if (colors) tl_value_set(e_value.RGB_MUL, fields[?"color"], false);
        if (maps)
            for (var i = 0; i < 3; i++)
                if (paths[i] != "") tl_value_set(ids[i], imported[i], false);
        tl_value_set_done()
        toast_new(e_toast.POSITIVE, "Material applied")
    }
    else
        toast_new(e_toast.WARNING, "Material not applied: a texture could not be imported.")
    ds_map_destroy(fields)
    motionforge_material_studio_finish()
}
