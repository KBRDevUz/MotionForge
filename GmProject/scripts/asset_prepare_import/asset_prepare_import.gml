/// @desc Converts supported external scene files without changing the current project.
/// @arg filename

function asset_prepare_import(fn)
{
	var ext = string_lower(filename_ext(fn));
	if (ext = ".bbmodel")
	{
		var scenepath = motionforge_blockbench_convert(fn, app.project_tempo);
		if (scenepath = "")
			return ""
		if (!file_exists_lib(scenepath))
		{
			message_set_caption("MotionForge - Blockbench")
			show_message(scenepath)
			return ""
		}
		fn = scenepath
		ext = ".miobject"
	}
	// Prisma3D preflight must precede the generic ZIP importer
	if (ext = ".prisma" || ext = ".proj" || ext = ".pobject" || ext = ".pclip" || ext = ".zip")
	{
		var report = motionforge_prisma_inspect(fn);
		if (report != "")
		{
			message_set_caption("MotionForge - Prisma3D")
			if (string_pos("Prisma3D native format analysis", report) = 1)
			{
				var importprompt = report + "\n\nImport an editable scene with supported geometry, hierarchy, animation, skinning, cameras, lights and audio? Source files and a detailed conversion report will be preserved.";
				if (ext = ".pclip")
					importprompt += "\n\nThis standalone clip creates editable target folders. It will not automatically bind to an existing model."
				if (question(importprompt))
				{
					var scenepath = motionforge_prisma_convert(fn, app.project_tempo, setting_project_folder + "/prisma3d");
					if (scenepath = "")
						return ""
					if (!file_exists_lib(scenepath))
					{
						show_message(scenepath)
						return ""
					}
					// Continue through the regular asset and history path using the prepared scene
					fn = scenepath
					ext = string_lower(filename_ext(fn))
				}
				else
				{
					if ((ext = ".prisma" || ext = ".zip") && question("Extract the original files and conversion manifest without conversion?"))
					{
						var result = motionforge_prisma_extract(fn);
						if (result != "")
							show_message(result)
					}
					return ""
				}
			}
			else
			{
				show_message(report)
				return ""
			}
		}
	}
	return fn
}

// Import a matching shader stage pair and refresh live engine uniform handles.
function action_toolbar_shader_import()
{
	var result = motionforge_shader_import();
	if (result = "OK")
	{
		with (obj_shader)
			shader_reload_handles()
		show_message("Shader imported and activated. Its original built-in source remains available after removing the override.")
	}
	else if (result != "")
		show_message(result)
}
