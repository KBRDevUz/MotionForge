function tab_properties_resources()
{
    if (res_edit != null)
    {
        tab_control(52)
        draw_control_surface(dx, dy, dw, 48, c_level_top, c_border, a_border, 1, 5)
        draw_set_font(font_value)
        draw_label(string_limit(res_edit.display_name, max(1, dw - 16)), dx + 8, dy + 14, fa_left, fa_middle, c_text_main, 1, font_value)
        var description = text_get("type/" + res_type_name_list[|res_edit.type]);
        if (is_cpp() && res_edit.type != e_res_type.PACK && res_edit.filename != "" &&
            file_exists_lib(project_folder + "/" + res_edit.filename))
            description = export_size(file_get_size(project_folder + "/" + res_edit.filename))
        draw_set_font(font_caption)
        draw_label(string_limit(description, max(1, dw - 16)), dx + 8, dy + 33, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
        tab_next()
    }

	// Preview selected resource
	tab_control(160)
	preview_draw(res_preview, dx, dy, dw, 160)
	tab_next()
	
	// List
	tab_control_sortlist(tab.resources.list)
	sortlist_draw(tab.resources.list, dx, dy, dw, tab_control_h, res_edit)
	tab_next()
	
	// Tools
	var grid = draw_action_grid_layout(dw, 5);
	tab_control(grid[1])
	draw_action_grid_surface(dx, dy, dw, grid)
	var pos = draw_action_grid_position(dx, dy, grid, 0);
	
	if (draw_button_icon("resources/new", pos[0], pos[1], 24, 24, false, icons.ASSET_IMPORT, null, false, "tooltip/resource/new"))
		action_toolbar_import_asset()
	
	var exportdisabled = !res_edit;
	if (res_edit != null && res_edit.type != e_res_type.PACK)
		exportdisabled = !file_exists_lib(project_folder + "/" + res_edit.filename)

	pos = draw_action_grid_position(dx, dy, grid, 1)
	if (draw_button_icon("preview/export", pos[0], pos[1], 24, 24, false, icons.ASSET_EXPORT, null, exportdisabled, "tooltip/resource/save"))
		action_res_export()
	
	pos = draw_action_grid_position(dx, dy, grid, 2)
	if (draw_button_icon("resources/reload", pos[0], pos[1], 24, 24, false, icons.REFRESH, null, (!res_edit || res_edit = mc_res), "tooltip/resource/reload"))
		action_res_reload()
	
	pos = draw_action_grid_position(dx, dy, grid, 3)
	if (draw_button_icon("resources/replace", pos[0], pos[1], 24, 24, false, icons.REPLACE, null, (!res_edit || res_edit = mc_res || res_edit.type = e_res_type.FROM_WORLD), "tooltip/resource/replace"))
		action_res_replace()
	
	pos = draw_action_grid_position(dx, dy, grid, 4)
	if (draw_button_icon("resources/remove", pos[0], pos[1], 24, 24, false, icons.DELETE, null, (!res_edit || res_edit = mc_res), "tooltip/resource/remove"))
		action_res_remove()
	
	tab_next()
	
	if (res_edit != null)
	{
		preview_edit = res_preview
		tab_properties_resources_edit()
	}
}
