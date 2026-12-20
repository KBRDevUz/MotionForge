function action_tl_rotpoint_all(point, preset = 0, combine = false)
{
	if (history_undo || history_redo)
	{
		with (history_data)
		{
			for (var t = 0; t < save_var_amount; t++)
			{
				with (save_id_find(save_var_save_id[t]))
				{
					var saved = history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t];
					rot_point = array_copy_1d(saved[0])
					rot_point_custom = saved[1]
					tl_update_rot_point()
				}
			}
		}
	}
	else
	{
		var hobj = history_save_var_start(action_tl_rotpoint_all, combine);
		with (obj_timeline)
		{
			if (!selected || lock || !value_type[e_value_type.ROT_POINT])
				continue
			var target, custom;
			target = point
			custom = rot_point_custom
			if (preset = 1 || preset = 2)
			{
				// Transform model bounds into its local space, not its world AABB.
				if (abs(value[e_value.SCA_X]) < 0.000001 || abs(value[e_value.SCA_Y]) < 0.000001 ||
					abs(value[e_value.SCA_Z]) < 0.000001)
					continue
				var localbounds = tl_get_bounds(true, matrix_inverse(matrix_render));
				if (localbounds = null)
					continue
				target = point3D_mul(point3D_add(localbounds[0], localbounds[1]), 0.5)
				if (preset = 2)
					target[Z] = localbounds[0][Z]
				custom = true
			}
			else if (preset = 3)
			{
				target = part_of = null && temp != null ? array_copy_1d(temp.rot_point) : point3D(0)
				custom = false
			}
			var before = [array_copy_1d(rot_point), rot_point_custom];
			var after = [array_copy_1d(target), custom];
			with (hobj)
				history_save_var(other.id, before, after)
			rot_point = array_copy_1d(target)
			rot_point_custom = custom
			tl_update_rot_point()
		}
	}
	tl_update_matrix()
}
