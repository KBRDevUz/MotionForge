/// @arg [filename]

function project_save(fn = "")
{
	if (fn = "")
		fn = project_file
	if (fn = "")
	{
		error("error/save_project")
		return false
	}
	
	log("Saving project", fn)
	
	save_folder = project_folder
	load_folder = project_folder
	log("save_folder", save_folder)
	log("load_folder", load_folder)
	
	debug_timer_start()
	
	project_save_start(fn, true)
	project_save_project()
	project_save_render()
	project_save_environment()
	project_save_objects()
	project_save_markers()
	if (is_cpp())
	{
		json_save_object_done()
		var saved = motionforge_project_write(buffer_current, buffer_tell(buffer_current), fn);
		buffer_delete(buffer_current)
		if (!saved)
		{
			debug_timer_stop("project_save")
			message_set_caption("MotionForge")
			show_message(text_get("recovery/save_failed") + "\n\n" + motionforge_recovery_last_error())
			return false
		}
	}
	else
		project_save_done()
	
	debug_timer_stop("project_save")
	log("Project saved")
	
	if (!string_contains(filename_ext(fn), "backup"))
	{
		project_changed = false
		recent_add_wait = true
	}
	return true
}
