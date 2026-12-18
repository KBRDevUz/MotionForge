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



// Rest transforms are local to a rigid bone's authored parent. This is not
// a rewrite of imported skinned-mesh bind matrices.
function rigid_bone_pose(tl)
{
    return [tl.value[e_value.POS_X], tl.value[e_value.POS_Y], tl.value[e_value.POS_Z],
            tl.value[e_value.ROT_X], tl.value[e_value.ROT_Y], tl.value[e_value.ROT_Z],
            tl.value[e_value.SCA_X], tl.value[e_value.SCA_Y], tl.value[e_value.SCA_Z]]
}

function rigid_bone_editable()
{
    if (tl_edit_amount != 1 || tl_edit == null || !instance_exists(tl_edit) || !tl_edit.rig_bone || tl_edit.lock)
        return false
    for (var i = 0; i < ds_list_size(project_timeline_list); i++)
    {
        var candidate = project_timeline_list[|i];
        if (candidate.selected && candidate != tl_edit)
            return false
    }
    return true
}

function action_rigid_bone_capture()
{
    if (history_undo || history_redo)
    {
        var joint = save_id_find(history_data.rig_rest_id);
        if (instance_exists(joint) && joint.rig_bone)
            joint.rig_rest_pose = array_copy_1d(history_undo ? history_data.rig_rest_before : history_data.rig_rest_after)
        return 0
    }
    if (!rigid_bone_editable())
        return 0
    action_tl_play_break()
    var pose = rigid_bone_pose(tl_edit);
    for (var i = 0; i < 9; i++)
        if (!is_real(pose[i]) || !(abs(pose[i]) <= 16000000))
            return 0
    var record = history_set(action_rigid_bone_capture);
    record.rig_rest_id = save_id_get(tl_edit)
    record.rig_rest_before = array_copy_1d(tl_edit.rig_rest_pose)
    record.rig_rest_after = array_copy_1d(pose)
    tl_edit.rig_rest_pose = pose
}

function action_rigid_bone_restore()
{
    if (!rigid_bone_pose_editable() || array_length(tl_edit.rig_rest_pose) != 9)
        return 0
    var pose = array_copy_1d(tl_edit.rig_rest_pose);
    var channels = [e_value.POS_X, e_value.POS_Y, e_value.POS_Z,
                    e_value.ROT_X, e_value.ROT_Y, e_value.ROT_Z,
                    e_value.SCA_X, e_value.SCA_Y, e_value.SCA_Z];
    // Use the ordinary keyframe transaction so rendering and Undo/Redo see
    // precisely the same nine channels as manual editing.
    tl_value_set_start(action_rigid_bone_restore, false)
    for (var i = 0; i < 9; i++)
        tl_value_set(channels[i], pose[i], false)
    tl_value_set_done()
}

// Pose operations apply at the playhead, never to unrelated selected keyframes.
function rigid_bone_pose_editable()
{
    if (!rigid_bone_editable())
        return false
    for (var i = 0; i < ds_list_size(project_timeline_list); i++)
        if (project_timeline_list[|i].keyframe_select != null)
            return false
    return true
}

function action_rigid_bone_mirror_x()
{
    if (!rigid_bone_pose_editable())
        return 0
    action_tl_play_break()
    var pose = rigid_bone_pose(tl_edit);
    for (var i = 0; i < 9; i++)
        if (!is_real(pose[i]) || !(abs(pose[i]) <= 16000000))
            return 0
    // R' = reflection * R * reflection. Reflect local translation X and
    // negate rotations around Y and Z; keep rotation X and all scale axes.
    tl_value_set_start(action_rigid_bone_mirror_x, false)
    tl_value_set(e_value.POS_X, -pose[0], false)
    tl_value_set(e_value.ROT_Y, -pose[4], false)
    tl_value_set(e_value.ROT_Z, -pose[5], false)
    tl_value_set_done()
}

// Limit recursive native duplication to a pure, bounded bone hierarchy.
// Reject malformed trees, attached meshes, other scene objects and locks.
function rigid_bone_branch_copyable(root)
{
    var pending = [root];
    for (var i = 0; i < array_length(pending); i++)
    {
        var joint = pending[i];
        if (!instance_exists(joint) || !joint.rig_bone || joint.lock)
            return false
        if (array_length(pending) + ds_list_size(joint.tree_list) > 256)
            return false
        for (var j = 0; j < ds_list_size(joint.tree_list); j++)
        {
            var child = joint.tree_list[|j];
            if (!instance_exists(child) || child.parent != joint)
                return false
            for (var k = 0; k < array_length(pending); k++)
                if (pending[k] == child)
                    return false
            array_add(pending, child)
        }
    }
    return true
}

function action_rigid_bone_delete_leaf()
{
    if (!rigid_bone_editable() || ds_list_size(tl_edit.tree_list) != 0)
        return 0
    // No recursive deletion from the rig inspector. Explicitly detach or
    // reparent a bone's children first, so geometry is never lost by mistake.
    list_item_value = null
    action_tl_remove()
}

function action_rigid_bone_duplicate_branch()
{
    if (!rigid_bone_editable() || !rigid_bone_branch_copyable(tl_edit))
        return 0
    list_item_value = null
    action_tl_duplicate()
}
