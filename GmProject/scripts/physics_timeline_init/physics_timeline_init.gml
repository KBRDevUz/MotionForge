/// @desc Initialize opt-in physics settings on a timeline
function physics_timeline_init()
{
	// Mode, shape, mass, bounce, friction, damping, velocity XYZ, gravity scale, bake frames, launch frame
	physics_settings = [ 0, 5, 1, 0.3, 0.5, 0.05, 0, 0, 0, 1, 120, 0, 1, 1, 0, 0, 0, 0 ]
	physics_link = ""
	physics_link_missing = false
}


