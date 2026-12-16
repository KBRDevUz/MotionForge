function app_update_interface()
{
	menu_button_mouseon = false
	
	if (setting_reduced_motion || update_interface_wait)
	{
		interface_update_instant()
		update_interface_wait = false
	}
	
	var compact = setting_interface_compact;
    if (array_length(sdk_ui_palette) == 14 && sdk_ui_palette[1] != 0) compact = sdk_ui_palette[1] == 1;
    if (window_height <= 700 || compact)
	{
		ui_large_height = 24
		ui_small_height = 20
		window_compact = true
	}
	else
	{
		ui_large_height = 32
		ui_small_height = 24
		window_compact = false
	}
	
	if (current_time < update_interface_timeout)
		interface_update()
    plugin_sdk_ui_overlay()
}

