/// @desc Destroy event of obj_particle.

function particle_event_destroy()
{
	ds_list_delete_value(creator.particle_list, id)
}
