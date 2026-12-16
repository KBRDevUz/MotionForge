/// @desc Destroy event of obj_particle.

function particle_event_destroy()
{
	// Environment particles are transient and must never touch an editor spawner
	if (creator = app)
		ds_list_delete_value(render_weather_particle_list, id)
	else
		ds_list_delete_value(creator.particle_list, id)
}
