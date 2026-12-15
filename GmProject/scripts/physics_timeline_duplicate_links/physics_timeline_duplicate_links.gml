/// @desc Remap copied chain targets after every selected timeline has been duplicated
function physics_timeline_duplicate_links()
{
	with (obj_timeline)
	{
		if (!instance_exists(copy) || physics_link = "" || physics_link_missing)
			continue
		var target = save_id_find(physics_link);
		if (!instance_exists(target))
		{
			copy.physics_link_missing = true
			continue
		}
		if (target.object_index != obj_timeline)
		{
			copy.physics_link_missing = true
			continue
		}
		if (instance_exists(target.copy))
			copy.physics_link = target.copy.save_id
	}
}
