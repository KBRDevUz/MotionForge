function app_update_backup()
{
	// Unsaved drafts are protected as well as projects with an on-disk folder
	if (window_busy = "" && project_changed && setting_backup && backup_next && current_time > backup_next)
	{
		backup_text_ani += 0.04 * delta
		if (backup_text_ani > 1)
		{
			var saved = project_backup();
			backup_text_ani = saved ? 4 : 0
		}
	}
	else
		backup_text_ani -= 0.04 * delta

	backup_text_ani = clamp(backup_text_ani, 0, 4)
}
