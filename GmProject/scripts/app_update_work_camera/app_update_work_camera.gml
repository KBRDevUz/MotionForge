function app_update_work_camera()
{
	if (cam_work_jump)
	{
		cam_work_jump = false
		return 0
	}
	
	// Object selection is not a camera command. Keep the explicitly framed world pivot.
	if (cam_work_focus_tl != null && !instance_exists(cam_work_focus_tl))
		cam_work_focus_tl = null

	cam_work_zoom += (cam_work_zoom_goal - cam_work_zoom) / max(1, 3 / delta)
	if (abs(cam_work_zoom_goal - cam_work_zoom) < 0.001)
		cam_work_zoom = cam_work_zoom_goal

	//cam_work_zoom = clamp(cam_work_zoom, 1, project_render_distance)
	
	if (cam_work_focus_last[X] != cam_work_focus[X] || 
		cam_work_focus_last[Y] != cam_work_focus[Y] || 
		cam_work_focus_last[Z] != cam_work_focus[Z])
		camera_work_set_angle()
	
	cam_work_focus_last = point3D_copy(cam_work_focus)
	camera_work_set_from()
}
