function project_backup()
{
	// Commit the new snapshot before retention can remove an older one
	var saved = project_recovery_snapshot("autosave");
	project_reset_backup()
	if (!saved)
		toast_new(e_toast.WARNING, "Automatic recovery could not be saved. " + motionforge_recovery_last_error())
	return saved
}
