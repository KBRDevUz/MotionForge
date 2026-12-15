/// @desc Preserve the current scene before a potentially destructive operation.
/// @arg reason

function project_recovery_checkpoint(reason)
{
	if (!is_cpp() || benchmark_mode)
		return true
	if (!project_changed && ds_list_size(project_timeline_list) = 0)
		return true
	if (project_recovery_snapshot(reason))
		return true

	message_set_caption("MotionForge")
	show_message(text_get("recovery/checkpoint_failed") + "\n\n" + motionforge_recovery_last_error())
	return false
}
