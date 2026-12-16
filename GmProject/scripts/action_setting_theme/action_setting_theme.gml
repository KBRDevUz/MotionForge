function action_setting_theme(theme)
{
	if (is_cpp() && sdk_ui_base_theme != null)
    {
        if (!motionforge_plugin_ui_clear())
        {
            toast_new(e_toast.WARNING,"Cannot clear plugin appearance settings.");
            return 0;
        }
        plugin_sdk_ui_release();
    }
    setting_theme = theme
	update_interface_timeout = current_time + 10000
}

