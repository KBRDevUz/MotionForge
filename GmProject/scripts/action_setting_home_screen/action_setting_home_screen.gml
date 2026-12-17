function action_setting_home_screen()
{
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
            if (!project_save()) return false;
        }
		else if (btn != 1)
			return 0
	}
	
	log("Returning to home screen")
	
	if (setting_home_screen_fullscreen)
		window_state = "startup"
	
	project_reset()
	window_busy = ""
	
	settings_menu_ani = 0
	settings_menu_ani_type = ""
	
	context_menu_close()
	tab_close_all()
	
	if (setting_home_screen_fullscreen)
		popup_close()
	else
		popup_switch(popup_startup)
}
