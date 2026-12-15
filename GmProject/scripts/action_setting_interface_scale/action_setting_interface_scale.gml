function action_setting_interface_scale(value)
{
	// Zero selects Auto while keeping the last manual size in the existing settings file
	setting_interface_scale_auto = (value == 0)
	if (!setting_interface_scale_auto)
		setting_interface_scale = clamp(value, 0.75, 3)
	interface_scale_set(setting_interface_scale_auto ? 0 : setting_interface_scale)
}
