/// @desc Updates length of markers in the animation.

function tl_update_marker_length()
{
	app.timeline_marker_length = 0
	
	with (obj_marker)
		app.timeline_marker_length = max(pos + max(0,shot_length), app.timeline_marker_length)
}
