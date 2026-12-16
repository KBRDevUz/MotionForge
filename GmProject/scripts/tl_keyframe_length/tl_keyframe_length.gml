/// @arg keyframe

function tl_keyframe_length(kf)
{
	if (kf.timeline.type = e_tl_type.AUDIO_TRACK && kf.value[e_value.SOUND_OBJ] != null && kf.value[e_value.SOUND_OBJ].ready)
		return max(0, (kf.value[e_value.SOUND_PITCH] <= 0 || kf.value[e_value.SOUND_OBJ].sound_samples <= 0 ? 0 : ((((kf.value[e_value.SOUND_OBJ].sound_samples / sample_rate) / kf.value[e_value.SOUND_PITCH]) + kf.value[e_value.SOUND_END] - kf.value[e_value.SOUND_START]) * app.project_tempo)))
	
	return 0
}


// SOUND_START and elapsed are timeline seconds. The audio backend expects
// source seconds. Pitch changes the timeline duration, not the source duration.
function tl_audio_start_position(start, elapsed, pitch, duration)
{
	if (pitch <= 0 || duration <= 0)
		return 0
	return (max(0, start + elapsed) * pitch) mod duration
}
