function render_set_projection(from, to, up, fov, aspect, znear, zfar, squeeze = 1)
{
	var mv = matrix_create_lookat(from, to, up);
	var mp = camera_cinematic_projection(fov, aspect, znear, zfar, squeeze);
	
	camera_set_view_mat(cam_render, mv)
	camera_set_proj_mat(cam_render, mp)
	camera_apply(cam_render)
}
