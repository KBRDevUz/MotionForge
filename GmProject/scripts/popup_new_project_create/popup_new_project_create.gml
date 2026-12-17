/// @desc Creates the project from the popup settings.

function popup_new_project_create()
{
	popup_switch_to = null
	if (project_create())
	{
		window_state = ""
		render_world_changed()
		view_changed()
	}
}
