/// @desc Include a chain's referenced bodies when exporting selected objects
function physics_timeline_save_links()
{
	if (physics_link = "" || physics_link_missing)
		return 0
	var target = save_id_find(physics_link);
	if (instance_exists(target) && target.object_index = obj_timeline)
		with (target)
			tl_save()
}
