/// @desc Remap imported chain links before a same-ID object in the destination can be selected
function physics_timeline_relink()
{
	physics_link_missing = false
	if (physics_link = "")
		return 0
	if (!ds_map_exists(save_id_map, physics_link))
	{
		physics_link_missing = true
		return 0
	}
	physics_link = value_get_string(save_id_map[?physics_link], physics_link)
	var target = save_id_find(physics_link);
	physics_link_missing = !instance_exists(target)
	if (!physics_link_missing)
		physics_link_missing = target.object_index != obj_timeline
}
