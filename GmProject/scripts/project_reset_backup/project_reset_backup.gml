function project_reset_backup()
{
	backup_next = current_time + 1000 * 60 * max(1, setting_backup_time)
}
