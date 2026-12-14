/// @desc Changes project weather, with undo and redo.
function action_env_weather(mode)
{
	if (mode != "rain" && mode != "snow")
		mode = "clear"

	if (env_weather = mode)
		return 0

	if (!history_undo && !history_redo)
		history_set_var(action_env_weather, env_weather, mode, false)

	env_weather = mode
	render_samples = -1
	view_changed()
}
