function tab_properties_library()
{
    if (is_cpp())
    {
        tab_control(34)
        if (draw_button_label("library/character_studio", dx, dy, dw, icons.JOINT_SMALL, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Character Studio"))
        {
            action_character_studio()
            return 0
        }
        tab_next()
    }
	// Preview selected template
	tab_control(160)
	preview_draw(tab.library.preview, dx, dy, dw, 160)
	tab_next()
	
	// List
	tab_control_sortlist(tab.library.list)
	sortlist_draw(tab.library.list, dx, dy, dw, tab_control_h, temp_edit)
	tab_next()
	
	// Tools
	var grid = draw_action_grid_layout(dw, 4);
	tab_control(grid[1])
	draw_action_grid_surface(dx, dy, dw, grid)
	var pos = draw_action_grid_position(dx, dy, grid, 0);
	
	if (draw_button_icon("library/new", pos[0], pos[1], 24, 24, false, icons.ASSET_ADD, null, false, "tooltip/template/new"))
		bench_open = true
	
	pos = draw_action_grid_position(dx, dy, grid, 1)
	if (draw_button_icon("library/animate", pos[0], pos[1], 24, 24, false, icons.ASSET_INSTANCE, null, temp_edit = null, "tooltip/template/animate"))
		action_lib_animate()
	
	pos = draw_action_grid_position(dx, dy, grid, 2)
	if (draw_button_icon("library/duplicate", pos[0], pos[1], 24, 24, false, icons.DUPLICATE, null, temp_edit = null, "tooltip/template/duplicate"))
		action_lib_duplicate()
	
	pos = draw_action_grid_position(dx, dy, grid, 3)
	if (draw_button_icon("library/remove", pos[0], pos[1], 24, 24, false, icons.DELETE, null, temp_edit = null, "tooltip/template/remove"))
		action_lib_remove()
	
	tab_next()
	
	if (temp_edit = null)
		return 0
	
	// Name
	tab_control_textfield(false)
	tab.library.tbx_name.text = temp_edit.name
	draw_textfield("library/name", dx, dy, dw, 24, tab.library.tbx_name, action_lib_name, temp_edit.display_name, "left")
	tab_next()
	
	switch (temp_edit.type)
	{
		case e_temp_type.CHARACTER:
		case e_temp_type.EQUIPMENT:
		case e_temp_type.SPECIAL_BLOCK:
		case e_temp_type.MODEL_PART:
			tab_properties_library_character()
			break
		
		case e_temp_type.MODEL:
			tab_properties_library_model()
			break	
		
		case e_temp_type.ITEM:
			tab_properties_library_item()
			break
		
		case e_temp_type.SCENERY:
		case e_temp_type.BLOCK:
			tab_properties_library_block(tab.library)
			break
		
		case e_temp_type.PARTICLE_SPAWNER:
			tab_properties_library_particles()
			break
		
		case e_temp_type.TEXT:
			tab_properties_library_text()
			break
		
		case e_temp_type.CUBE: 
		case e_temp_type.CONE: 
		case e_temp_type.CYLINDER: 
		case e_temp_type.SPHERE: 
		case e_temp_type.SURFACE:
			tab_properties_library_shape()
			break
	}
}
