/// @desc Creates a new project from the saveas dialog settings.

function project_save_as()
{
	var dirname = setting_project_folder + popup_save_as.folder;
	
	directory_create_lib(setting_project_folder)
	directory_create_lib(dirname)
	
	if (!directory_exists_lib(dirname))
	{
		error("error/new_project_access")
		return 0
	}
	
	log("Saving project as new", dirname)
	var oldname, oldauthor, olddescription, oldfolder, oldfile, oldload, oldsave, oldchanged, oldrecent;
	oldname = project_name
	oldauthor = project_author
	olddescription = project_description
	oldfolder = project_folder
	oldfile = project_file
	oldload = load_folder
	oldsave = save_folder
	oldchanged = project_changed
	oldrecent = recent_add_wait
	
	project_name = popup_save_as.tbx_name.text
	project_author = popup_save_as.tbx_author.text
	project_description = popup_save_as.tbx_description.text
	
	load_folder = project_folder
	project_folder = dirname
	project_file = project_folder + "/" + filename_get_valid(project_name) + ".miproject"
	project_changed = true
	save_folder = project_folder
	
	with (obj_resource)
		if (id != mc_res)
			res_save()
	
	if (!project_save())
	{
		// Keep the working project and Save As dialog available after a failed write
		project_name = oldname
		project_author = oldauthor
		project_description = olddescription
		project_folder = oldfolder
		project_file = oldfile
		load_folder = oldload
		save_folder = oldsave
		project_changed = oldchanged
		recent_add_wait = oldrecent
		return false
	}
	popup_close()
	
	toast_new(e_toast.POSITIVE, text_get("alert/project_created"))
	toast_add_action("alert/project_created_view", open_url, project_folder)
	return true
}

