function physics_timeline_eligible(tl)
{
	if (!instance_exists(tl) || tl.parent != app || tl.part_of != null)
		return false

	switch (tl.type)
	{
		case e_tl_type.CHARACTER:
		case e_tl_type.EQUIPMENT:
		case e_tl_type.MODEL:
		case e_tl_type.ITEM:
		case e_tl_type.SCENERY:
		case e_tl_type.BLOCK:
		case e_tl_type.SPECIAL_BLOCK:
		case e_tl_type.TEXT:
		case e_tl_type.CUBE:
		case e_tl_type.CONE:
		case e_tl_type.CYLINDER:
		case e_tl_type.SPHERE:
		case e_tl_type.SURFACE:
		case e_tl_type.STRUCTURE:
			return true
	}
	return false
}
