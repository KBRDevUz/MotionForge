function marker_event_create()
{
	pos = round(app.timeline_marker)
	color = 0
	name = text_get("timeline/marker/new")
	edit_pos = null
	// Optional native shot; ordinary timeline markers remain unchanged
	shot_camera_id = ""
	shot_length = 0
	
	save_id = ""
	save_id = save_id_create()
	loaded = false
}
