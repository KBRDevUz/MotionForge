/// @desc Converts supported external scene files without changing the current project.
/// @arg filename

function asset_prepare_import(fn, openproject = false)
{
	var ext = string_lower(filename_ext(fn));
	if (ext = ".obj" || ext = ".glb")
	{
		var meshpath = motionforge_mesh_convert(fn);
		if (meshpath = "")
			return ""
		if (!file_exists_lib(meshpath))
		{
			message_set_caption("MotionForge - Mesh import")
			show_message(meshpath)
			return ""
		}
		return meshpath
	}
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
				// Prisma documents open as native editable scenes automatically:
				// no Yes/No conversion prompt and no second file/folder picker.
				var scenepath = motionforge_prisma_convert(fn, openproject ? 0 : app.project_tempo, motionforge_prisma_workspace_root());
				if (scenepath = "")
					return ""
				if (!file_exists_lib(scenepath))
				{
					show_message(scenepath)
					return ""
				}
				fn = scenepath
				ext = string_lower(filename_ext(fn))
			}
			else
			{
				show_message(report)
				return ""
			}
		}
	}
	// Ordinary template ZIPs are inspected recursively after the Prisma probe.
	if (ext = ".zip" && is_cpp())
	{
		var templatepath = motionforge_mine_archive(fn);
		if (templatepath = "Template archive import cancelled.")
			return ""
		if (templatepath != "")
		{
			if (!file_exists_lib(templatepath))
			{
				message_set_caption("MotionForge - Template import")
				show_message(templatepath)
				return ""
			}
			fn = templatepath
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

