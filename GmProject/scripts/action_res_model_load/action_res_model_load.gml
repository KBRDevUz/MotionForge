/// @arg filename
/// @arg [head save ID]

function action_res_model_load(fn,headid = "")
{
    if (history_undo)
    {
        with (history_data)
        {
            history_destroy_loaded()
            if (model_import_head != "") history_restore_tl_select()
        }
    }
    else
    {
        var hobj = null;
        if (history_redo)
        {
            hobj = history_data
            fn = hobj.filename
            headid = hobj.model_import_head
        }
        var head = null;
        if (headid != "")
        {
            head = character_head_for(save_id_find(headid))
            if (head = null || save_id_get(head) != headid)
                return false
        }
        if (!file_exists_lib(fn)) return false
        if (!history_redo)
        {
            hobj = history_set(action_res_model_load)
            hobj.model_import_head = headid
            hobj.model_import_ids = []
            if (head != null) with (hobj) history_save_tl_select()
        }

        var res = new_res(fn,e_res_type.MODEL);
        res.loaded = !res.replaced
        if (res.replaced)
        {
            res_edit = res
            action_res_replace(fn)
        }
        else
            with (res) res_load()
        if (res.model_file = null)
        {
            if (!res.replaced) with (res) instance_destroy()
            return false
        }

        // The exact prepared model gets the same save IDs on redo so later
        // parenting and animation history still refers to the recreated tracks
        var oldids = hobj.model_import_ids;
        if (history_redo && !res.replaced && array_length(oldids) >= 3 && save_id_find(oldids[0]) = null)
            res.save_id = oldids[0]
        var temp = new_obj(obj_template), imported = null;
        with (temp)
        {
            loaded = true
            type = e_temp_type.MODEL
            model_tex = null
            model_tex_material = null
            model_tex_normal = null
            model = res
            if (history_redo && array_length(oldids) >= 3 && save_id_find(oldids[1]) = null)
                save_id = oldids[1]
            temp_update()
            imported = temp_animate()
            with (imported)
            {
                loaded = true
                if (history_redo && array_length(oldids) >= 3 && save_id_find(oldids[2]) = null)
                    save_id = oldids[2]
                for (var p = 0; p < ds_list_size(part_list); p++)
                {
                    var part = part_list[|p];
                    part.loaded = true
                    if (history_redo && p+3 < array_length(oldids))
                    {
                        var pair = oldids[p+3];
                        if (part.model_part_name = pair[0] && save_id_find(pair[1]) = null)
                            part.save_id = pair[1]
                    }
                }
                if (head != null)
                {
                    inherit_position = true
                    inherit_rotation = true
                    inherit_scale = true
                    inherit_alpha = false
                    inherit_color = false
                    inherit_texture = false
                    inherit_rot_point = false
                    tl_set_parent(head,-1,false,null,false)
                }
            }
            temp_add_lists()
        }
        var ids = [save_id_get(res),save_id_get(temp),save_id_get(imported)];
        with (imported)
        {
            for (var p = 0; p < ds_list_size(part_list); p++)
            {
                var part = part_list[|p];
                array_add(ids,[part.model_part_name,save_id_get(part)])
            }
            if (head != null) tl_select_single()
        }
        with (hobj)
        {
            filename = fn
            model_import_ids = ids
            history_save_loaded()
        }
    }
    tl_update_length()
    tl_update_list()
    tl_update_matrix()
    app_update_tl_edit()
    project_reset_loaded()
    project_update_counts()
    view_changed()
    return !history_undo
}
