function physics_timeline_copy(to)
{
	to.physics_settings = array_copy_1d(physics_settings)
	to.physics_link = physics_link
	to.physics_link_missing = physics_link_missing
}
