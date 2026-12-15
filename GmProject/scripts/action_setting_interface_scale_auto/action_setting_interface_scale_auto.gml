function action_setting_interface_scale_auto(enabled)
{
	setting_interface_scale_auto = enabled
	interface_scale_set(setting_interface_scale_auto ? 0 : setting_interface_scale)
}
