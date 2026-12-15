function physics_sample_position(positions, frame)
{
	var first, second, blend;
	first = floor(frame)
	second = min(first + 1, ds_list_size(positions) - 1)
	blend = frame - first
	var a, b;
	a = positions[|first]
	b = positions[|second]
	return point3D(lerp(a[|X], b[|X], blend), lerp(a[|Y], b[|Y], blend), lerp(a[|Z], b[|Z], blend))
}
