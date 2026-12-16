/// @arg source
/// @arg destination

function file_copy_lib(src, dest)
{
	if (src = dest)
		return file_exists_lib(src)
	
	return external_call(lib_file_copy, src, dest)
}
