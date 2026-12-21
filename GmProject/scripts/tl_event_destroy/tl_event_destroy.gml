/// @desc Destroy event of timelines.

function tl_event_destroy()
{
    if (is_cpp() && mesh_motion_is_live(model_mesh_motion_payload))
        motionforge_mesh_live_reset(id)
	if (obj_edit = id)
	{
		obj_edit = null
		with (app)
			tab_close(object_editor)
	}

	if (!delete_ready)
		tl_remove_clean()
}
