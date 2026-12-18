function action_tl_physics_value(value, add = false)
{
	if (history_undo || history_redo)
	{
		with (history_data)
		{
			for (var t = 0; t < save_var_amount; t++)
			{
				with (save_id_find(save_var_save_id[t]))
					physics_settings[other.physics_setting_index] = history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t]
			}
		}
		return 0
	}

	var index, hobj;
	index = axis_edit
	if (index < 0 || index > 17)
		return 0
	hobj = history_save_var_start(action_tl_physics_value, true)
	hobj.physics_setting_index = index
	with (obj_timeline)
	{
		if (!selected || lock || (!physics_timeline_eligible(id) && index != 0))
			continue
		var changed = physics_setting_clamp(index, physics_settings[index] * add + value);
		with (hobj)
			history_save_var(other.id, other.physics_settings[index], changed)
		physics_settings[index] = changed
	}
}


