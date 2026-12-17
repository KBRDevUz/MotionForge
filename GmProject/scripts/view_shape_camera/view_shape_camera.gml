/// @desc Renders a camera shape.
/// @arg timeline

function view_shape_camera(tl)
{
	var cameramat = camera_cinematic_matrix(tl);
	// Box
	view_shape_box(point3D(-3.5, -5, -4), point3D(3.5, 5, 4), cameramat)
	
	// Rolls
	view_shape_circle(point3D(0, 3, 6.5), 2.5, cameramat)
	view_shape_circle(point3D(0, -3, 6.5), 2.5, cameramat)
	
	// Lens
	var lens = [
		point3D(-1.5, 5, -1.5),
		point3D(-1.5, 5, 1.5),
		point3D(1.5, 5, -1.5),
		point3D(1.5, 5, 1.5),
		point3D(-3, 9, -3),
		point3D(-3, 9, 3),
		point3D(3, 9, -3),
		point3D(3, 9, 3)
	];
	view_shape_draw(lens, cameramat)
}
