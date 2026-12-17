/// @arg [filename]

function action_toolbar_open(fn = "")
{
	if (fn = "")
		fn = file_dialog_open_project()
	if (fn = "")
		return false
	if (!file_exists_lib(fn))
	{
		error("error/open_project_exists")
		return false
	}
	
	if (project_changed)
	{
		var btn = motionforge_confirm_changes("MotionForge", text_get("question/confirm_open", project_name), text_get("question/save"), text_get("question/dont_save"), text_get("question/cancel"));
		if (btn = 0)
		{
			if (project_file = "")
			{
				action_toolbar_save_as()
				return false
			}
			if (!project_save())
				return false
		}
		else if (btn != 1)
			return false
	}			
	
	return project_load(fn)
}

