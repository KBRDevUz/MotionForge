/// @desc Opens a .miproject, .mproj, .mani project or zipped archive.
/// A file browser appears if no filename is given.
/// Formats:
/// 	0.1
/// 	0.2
/// 	0.5
/// 	0.6
/// 	0.7 DEMO
/// 	1.0.0 DEMO 2
/// 	1.0.0 DEMO 3 = added hasX in timeline, removed count in library, added spawn_rate, spawn_region toggle in particle types
/// 	1.0.0 DEMO 4 = added ground_z in particles, has_background, removed text_system_font_*, camera rotation and ratio, block_ani, pars in timelines, timeline zoom, pos
/// 	1.0.0 debug = shape hvoffset, map, closed, wind setting, char_model name, particle type iid, click->!lock, timeline depth, parent_pos, fog height, item_sheet, block_frames, new value types, shape face camera, timeline texture filtering & ssao, fog sky, render region
/// 	1.0.0 = timeline_repeat
/// 	1.0.5 = background_sunlight_follow
/// 	1.0.5 2 = timeline fog, timeline_marker
/// 	1.0.6 = new mobs
/// 	1.0.6 2 = camera size in keyframes
/// 	CB 1.0.0 = Community Build format
/// 	CB 1.0.2 PRE = Community Build 1.0.2 pre-release format
/// 	CB 1.0.2 = Community Build 1.0.2 format
/// 	CB 1.0.3 = Community Build 1.0.3 format
/// 	1.1.0 PRE 1 = redone in JSON
/// 	1.1.0 PRE 3 = workbench model settings
/// 	1.1.0 = finalized 1.1 JSON format
/// 	1.1.3 = separate X, Y and Z bend angles
/// 	1.2.0 PRE 1 = more keyframable background values and revised glow alpha
/// 	1.2.0 PRE 3 = watermark anchors and scale
/// 	1.2.2 = special block part roots
/// 	1.2.3 PRE 2 = template particles, launch angles and camera bokeh values
/// 	1.2.5 = camera aperture blade amount and angle
/// 	2.0.0 PRE 1 = initial 2.0 project format
/// 	2.0.0 PRE 5 = material maps, generalized patterns, revised clouds, background and camera values
/// 	2.1.0 = path shape settings, normalized texture animation speed, new render settings, camera effects, structures and new type names
/// @arg [filename]

function project_load(fn = "")
{
	if (fn = "")
		fn = file_dialog_open_project()
	
	if (fn = "")
		return false
	
	if (!file_exists_lib(fn))
		return false
	if (!project_recovery_checkpoint("before-open"))
		return false

	// Prepare foreign scenes before resetting the current scene
	var sourcefn, imported, importtempo;
	sourcefn = fn
	importtempo = project_tempo
	fn = asset_prepare_import(fn, true)
	if (fn = "")
		return false
	imported = (fn != sourcefn || string_lower(filename_ext(fn)) = ".miobject")
	var name = filename_new_ext(filename_name(sourcefn), "");
	
	// If an archive is chosen, unzip it and look for valid projects
	if (string_lower(filename_ext(fn)) = ".zip")
	{
		unzip(fn)
		fn = file_find_single(unzip_directory, ".miproject;.mproj;.mani")
		if (!file_exists_lib(fn))
			fn = file_find_single(unzip_directory + name + "/", ".miproject;.mproj;.mani")
		
		if (!file_exists_lib(fn))
		{
			error("error/open_project_zip")
			return false
		}
        imported = true
	}
	
	if (!file_exists_lib(fn))
		return false
	
	// Post 1.1.0 (JSON)
	var ext, rootmap, legacy, buf;
	ext = string_lower(filename_ext(fn))
	if (ext = ".miproject" || ext = ".miobject" || string_contains(ext, ".backup"))
	{
		log("Opening project", fn)
		rootmap = project_load_start(fn)
		if (rootmap = null)
			return false
		
		// Foreign projects always open as unsaved native copies.
		if (rootmap[?"format"] = 46 && load_format = e_project.FORMAT_CTB_106)
			imported = true
		legacy = false
	}
	
	// Pre 1.1.0 (buffer)
	else if (ext = ".mproj" || ext = ".mani" || string_contains(ext, ".mbackup"))
	{
		log("Opening legacy project", fn)
		if (!project_load_legacy_start(fn))
			return false
		
		buf = buffer_current
		legacy = true
	}
	else
	{
		error("error/file_corrupted")
		return false
	}

	// Restore into a checked copy so later edits cannot change original assets
	var recovering, workspace;
	recovering = is_cpp() && motionforge_recovery_is_snapshot(fn)
	workspace = ""
	if (recovering)
		workspace = motionforge_recovery_prepare_restore(fn)
	else if (imported && is_cpp())
    {
        if (motionforge_prisma_is_workspace(filename_dir(fn)))
            workspace = filename_dir(fn)
        else
            workspace = motionforge_recovery_workspace()
    }
	if ((recovering || imported) && workspace = "")
	{
		message_set_caption("MotionForge")
		show_message(text_get("recovery/workspace_failed") + "\n\n" + motionforge_recovery_last_error())
		return false
	}
	
	project_reset(workspace)
	project_reset_loaded()
	
	project_file = (imported || recovering) ? "" : filename_new_ext(fn, ".miproject")
	project_folder = (imported || recovering) ? workspace : filename_dir(fn)
	project_name = name
	
	save_folder = project_folder
	load_folder = recovering ? workspace : filename_dir(fn)
	log("save_folder", save_folder)
	log("load_folder", load_folder)
	
	if (!legacy)
	{
		var envmap = rootmap[?"environment"];
		if (!ds_map_valid(envmap)) // Pre-2.1
			envmap = rootmap[?"background"]
			
		project_load_project(rootmap[?"project"])
		// Prisma conversions carry the user-facing source name, not their UUID filename.
		if (imported && ds_map_valid(rootmap[?"prisma_import"]))
		{
			var prismamap = rootmap[?"prisma_import"];
			var sourcename = prismamap[?"sourceName"];
			project_name = (is_string(sourcename) && sourcename != "") ? sourcename : name
		}
		else if (project_name = "")
			project_name = name
		if (imported && ext = ".miobject" && !ds_map_valid(rootmap[?"prisma_import"]))
			project_tempo = importtempo
		project_load_render(rootmap[?"render"])
		project_load_environment(envmap)
		project_load_objects(rootmap)
		project_load_markers(rootmap[?"markers"])
	}
	else
	{
		buffer_current = buf
		if (load_format >= e_project.FORMAT_100_DEMO_2)
		{
			project_load_legacy_project()
			project_load_legacy_objects()
			project_load_legacy_environment()
			project_load_legacy_work_camera()
		}
		else
			project_load_legacy_beta(true)
		
		buffer_delete(buffer_current)
	}
	
	// Update project
	project_load_find_save_ids(true)
	project_load_update()

	// When opening a Prisma scene as a project, preview its imported active camera.
	// Do not change the chosen camera when loading a saved native project or adding an asset.
	if (imported && !legacy && ds_map_valid(rootmap[?"prisma_import"]))
	{
		// New conversions set a specific camera ID in the project. Preserve it,
        // rather than replacing it with the UUID-ordered active-camera selector.
        if (view_main.camera = view_camera_work)
        {
            with (obj_timeline)
            {
                if (loaded && type = e_tl_type.CAMERA && value_inherit[e_value.VISIBLE] && !hide)
                {
                    other.view_main.camera = id
                    break
                }
            }
        }
        if (view_main.camera != view_camera_work)
            view_main.effects = true
	}

	project_reset_loaded()
	
	log("Project loaded")
	
	timeline_marker_previous = -1
	view_changed()
	
	// Save into newest format
	if (load_format < e_project.FORMAT_110_PRE_1)
	{
		if (!project_save())
		{
			// Loading succeeded; keep the original file and the loaded changes unsaved
			project_changed = true
			recent_add_wait = false
			return true
		}
		file_rename_lib(fn, fn + ".old")
	}
	
	if (!legacy && rootmap[?"format"] = 46 && load_format = e_project.FORMAT_CTB_106)
		toast_new(e_toast.WARNING, "Vexel project imported as a native copy. Vexel-only render and smoke effects may differ; the original is unchanged.")

	project_changed = (imported || recovering)
	recent_add_wait = !(imported || recovering)
	
	return true
}

