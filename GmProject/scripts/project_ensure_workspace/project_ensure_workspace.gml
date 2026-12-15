/// @desc Give an unsaved scene a private resource folder without marking it saved.

function project_ensure_workspace()
{
	if (project_folder != "")
	{
		if (directory_exists_lib(project_folder))
			return true
		error("error/save_project")
		return false
	}
	if (!is_cpp())
	{
		error("error/save_project")
		return false
	}

	var folder = motionforge_recovery_workspace();
	if (folder = "")
	{
		message_set_caption("MotionForge")
		show_message(text_get("recovery/workspace_failed") + "\n\n" + motionforge_recovery_last_error())
		return false
	}
	project_folder = folder
	return true
}
