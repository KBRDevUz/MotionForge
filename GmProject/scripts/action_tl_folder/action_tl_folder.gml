// rigkind: 0 ordinary folder, 1 root bone wrapping the selection,
// 2 child bone under the selected rigid bone. All use native timeline history.
function action_tl_folder(rigkind = 0)
{
    if (!history_undo && !history_redo && rigkind > 0)
    {
        if (tl_edit_amount != 1 || tl_edit = null || tl_edit.lock)
            return 0
        if (rigkind = 2 && !tl_edit.rig_bone)
            return 0
    }
	if (history_undo)
	{
		if (history_data.folder_parented)
			action_tl_parent(null, 0)

		with (history_data)
		{
			with (save_id_find(spawn_save_id))
			{
				tl_remove_clean()
				instance_destroy()
			}

			history_restore_tl_select()
			for (var t = 0; t < extend_amount; t++)
				with (save_id_find(extend_save_id[t]))
					tree_extend = other.extend_value[t]
		}
	}
	else
	{
		var hobj, tl, par;

		if (history_redo)
			hobj = history_data
		else
		{
			hobj = history_set(action_tl_folder)
			with (hobj)
			{
				history_save_tl_select()
				folder_rig_kind = rigkind
                folder_rig_parent = rigkind = 2 ? save_id_get(tl_edit) : null
                folder_parented = tl_edit_amount > 0 && rigkind != 2
                folder_shift = rigkind = 0 && keyboard_check(vk_shift)
				extend_amount = 0
			}
		}
		
		tl = new_tl(e_tl_type.FOLDER)
        if (hobj.folder_rig_kind > 0)
            with (tl)
            {
                rig_bone = true
                name = hobj.folder_rig_kind = 1 ? "Rig root" : "Bone"
                tl_update_display_name()
            }
        if (hobj.folder_rig_kind = 2)
        {
            with (tl)
                tl_set_parent(save_id_find(hobj.folder_rig_parent))
        }
        else if (tl_edit != null)
			with (tl)
				tl_set_parent(tl_edit.parent, ds_list_find_index(tl_edit.parent.tree_list, tl_edit))
		
		if (!history_redo)
			hobj.spawn_save_id = save_id_get(tl)
		
		if (hobj.folder_parented)
			action_tl_parent(tl, 0, hobj)

		par = tl.parent
		while (par != app)
		{
			if (!history_redo)
			{
				hobj.extend_save_id[hobj.extend_amount] = par.save_id
				hobj.extend_value[hobj.extend_amount] = par.tree_extend
				hobj.extend_amount++
			}
			
			par.tree_extend = true
			par = par.parent
		}

		if (!hobj.folder_shift)
			tl_deselect_all()
		
		with (tl)
		{
			tl_update_recursive_select()
			tl_select()
		}
	}
	
	tl_update_list()
	tl_update_matrix()
	
	app_update_tl_edit()
	project_update_counts()
}

