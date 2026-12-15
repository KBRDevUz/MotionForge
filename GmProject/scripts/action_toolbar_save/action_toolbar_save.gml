function action_toolbar_save()
{
	if (project_file = "")
	{
		action_toolbar_save_as()
		return false
	}
	if (directory_exists_lib(project_folder))
	{
		if (!project_save())
			return false
		toast_new(e_toast.POSITIVE, text_get("alert/project_saved"))
		return true
	}
	else
		error("error/save_project")
	return false
}

