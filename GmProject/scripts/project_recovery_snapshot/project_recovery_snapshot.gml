/// @desc Saves a verified recovery snapshot without changing the current project identity or dirty state.
/// @arg [reason]

function project_recovery_snapshot(reason = "autosave")
{
	var oldbuffer = buffer_current;
	var oldfilename = json_filename;
	var oldindent = json_indent;
	var oldempty = json_empty;
	var oldcomma = json_add_comma;
	var oldload = load_folder;
	var oldsave = save_folder;

	// Resource filenames stay relative to their original project directory
	load_folder = project_folder
	save_folder = project_folder
	project_save_start("", true)
	project_save_project()
	project_save_render()
	project_save_environment()
	project_save_objects()
	project_save_markers()
	json_save_object_done()
	var filename = motionforge_recovery_write(buffer_current, buffer_tell(buffer_current),
		project_file, project_folder, reason, setting_backup_amount);
	buffer_delete(buffer_current)

	buffer_current = oldbuffer
	json_filename = oldfilename
	json_indent = oldindent
	json_empty = oldempty
	json_add_comma = oldcomma
	load_folder = oldload
	save_folder = oldsave

	if (filename = "")
	{
		log("Recovery snapshot failed", motionforge_recovery_last_error())
		return false
	}
	log("Recovery snapshot saved", filename)
	return true
}
