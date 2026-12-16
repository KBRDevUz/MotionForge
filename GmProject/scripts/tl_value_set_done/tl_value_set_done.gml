function tl_value_set_done()
{
	with (app)
	{
		// Editing a selected keyframe does not necessarily move the playhead.
		// Evaluate its timeline now rather than waiting for a seek/playback.
		var evaluated = [];
		for (var k = 0; history_data != null && k < history_data.kf_set_amount; k++)
		{
			var target = save_id_find(history_data.kf_set_tl_save_id[k]);
			if (instance_exists(target) && !array_contains(evaluated, target))
			{
				array_push(evaluated, target)
				with (target)
					tl_update_values()
			}
		}
		tl_update_matrix()
		
		// Record keyframes, advance the marker and key the selected timelines
		if (timeline_record_keyframes && !timeline_playing)
		{
			timeline_marker = max(0, timeline_marker + timeline_record_keyframes_frames)
			timeline_marker_previous = timeline_marker - timeline_record_keyframes_frames
			action_tl_keyframes_create()
			app_update_tl_edit()
		}
	}
}
