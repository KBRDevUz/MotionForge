/// @arg camera

function camera_control_pan(cam)
{
	var mx, my, move, mat, vert;
	if (!window_has_focus())
		return 0
	mx = mouse_x - mouse_previous_x
	my = mouse_y - mouse_previous_y
	if (abs(mx) > 96 || abs(my) > 96)
		return 0
	mx = -mx / 8 * (.075 * (cam_work_zoom/50))
	my = my / 8 * (.075 * (cam_work_zoom/50))
	move = 4 * setting_move_speed
	
	if (!cam)
	{
		mat = matrix_create(vec3(0, 0, 0), vec3(cam_work_angle_look_z, 0, cam_work_angle_look_xy + 90), vec3(1))
		vert = vec3_mul_matrix(vec3(mx * move, 0, my * move), mat)
		
		cam_work_from[X] += vert[X]
		cam_work_from[Y] += vert[Y]
		cam_work_from[Z] += vert[Z]
		cam_work_focus = vec3_add(cam_work_focus, vert)
		cam_work_focus_last = point3D_copy(cam_work_focus)
		cam_work_focus_tl = null
	}
	else
	{
		if (mx = 0 && my = 0)
			return 0

		mat = matrix_create(vec3(0, 0, 0), vec3(-cam.value[e_value.ROT_X], 0, cam.value[e_value.ROT_Z] + 180), vec3(1))
		vert = vec3_mul_matrix(vec3(mx * move, 0, my * move), mat)
		
		// Set
		tl_value_set_start(camera_control_pan, true, false)
		tl_value_set(e_value.POS_X, vert[X], true)
		tl_value_set(e_value.POS_Y, vert[Y], true)
		tl_value_set(e_value.POS_Z, vert[Z], true)
		tl_value_set_done()
	}
}
