/// @desc Pin the first selected root object and link the remaining selected objects in timeline order
function action_tl_physics_chain(clear = false)
{
	var hobj;
	if (history_undo || history_redo)
	{
		hobj = history_data
		for (var i = 0; i < array_length(hobj.physics_config_ids); i++)
		{
			with (save_id_find(hobj.physics_config_ids[i]))
			{
				physics_settings = array_copy_1d(history_undo ? hobj.physics_config_old[i] : hobj.physics_config_new[i])
				physics_link = history_undo ? hobj.physics_link_old[i] : hobj.physics_link_new[i]
				physics_link_missing = history_undo ? hobj.physics_link_missing_old[i] : false
			}
		}
		return 0
	}

	var targets = [];
	for (var t = 0; t < ds_list_size(project_timeline_list); t++)
	{
		var tl = project_timeline_list[|t];
		if (tl.selected && !tl.lock && physics_timeline_eligible(tl))
			array_add(targets, tl)
	}

	if (array_length(targets) < (clear ? 1 : 2))
	{
		toast_new(e_toast.WARNING, text_get("physics/select_chain"))
		return 0
	}

	hobj = history_set(action_tl_physics_chain)
	hobj.physics_config_ids = []
	hobj.physics_config_old = []
	hobj.physics_config_new = []
	hobj.physics_link_old = []
	hobj.physics_link_new = []
	hobj.physics_link_missing_old = []
	for (var i = 0; i < array_length(targets); i++)
	{
		with (targets[i])
		{
			array_add(hobj.physics_config_ids, save_id)
			array_add(hobj.physics_config_old, array_copy_1d(physics_settings))
			array_add(hobj.physics_link_old, physics_link)
			array_add(hobj.physics_link_missing_old, physics_link_missing)
			physics_link_missing = false
			if (clear)
				physics_link = ""
			else
			{
				physics_settings[0] = (i = 0 ? 2 : 1)
				physics_settings[1] = 1
				physics_link = (i = 0 ? "" : targets[i - 1].save_id)
			}
			array_add(hobj.physics_config_new, array_copy_1d(physics_settings))
			array_add(hobj.physics_link_new, physics_link)
		}
	}
}
