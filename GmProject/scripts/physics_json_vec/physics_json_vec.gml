function physics_json_vec(point)
{
	return "[" + string_format(point[X], 0, 9) + "," + string_format(point[Y], 0, 9) + "," + string_format(point[Z], 0, 9) + "]"
}
