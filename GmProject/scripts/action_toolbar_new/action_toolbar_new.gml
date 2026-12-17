function action_toolbar_new()
{
	if (project_changed)
	{
		var btn = motionforge_confirm_changes("MotionForge", text_get("question/confirm_new", project_name), text_get("question/save"), text_get("question/dont_save"), text_get("question/cancel"));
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
			return 0
	}
	
	popup_new_project_clear()
	popup_show(popup_new_project)
}
