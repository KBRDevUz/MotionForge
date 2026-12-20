/// @desc Handle keyboard shortcuts.

function app_update_keyboard()
{
	if (debug_mode)
	{
		if (keyboard_check_pressed(vk_f7))
			minecraft_assets_reload()
	
		if (keyboard_check_pressed(vk_f8))
			open_url(file_directory_get())
	
		if (keyboard_check_pressed(vk_f9))
			open_url(working_directory)
	}
	
	if (keyboard_check_pressed(vk_f10))
		open_url(log_file_get())
	
	if (keyboard_check_pressed(vk_f11))
	{
		if (keyboard_check(vk_shift))
			debug_info_corner = (debug_info_corner + 1) mod 4
		else
			debug_info = (debug_info + 1) mod 4
	}

	// Block editor shortcuts while keeping popup textboxes and draggers active
	var blocked = (popup_current != null && popup_current.block);

	// Searchable native command palette. Ignore shortcuts while typing or a modal owns focus.
	if (is_cpp() && !blocked && popup_current = null && window_state = "" && window_busy = "" && !textbox_isediting &&
		keyboard_check(vk_control) && keyboard_check(vk_shift) && keyboard_check_pressed(ord("P")))
	{
		action_cinematic_command_palette()
		return 0
	}
	// Build shortcuts
	if (!blocked && app_update_keyboard_build())
		return 0

	// Place shortcuts
	if (!blocked && place_selection && window_state = "" && !textbox_isediting)
	{
		if (keyboard_check_pressed(vk_escape))
		{
			app_place_cancel()
			return 0
		}

		if (keybinds[e_keybind.TOOL_PLACE].pressed)
		{
			app_place_stop(true)
			return 0
		}
	}

	// Workbench shortcuts
	if (!blocked)
		app_update_keyboard_bench()
	
	if (!blocked && window_state = "" && (window_busy = "" || settings_menu_name = "colorpicker") && !textbox_isediting)
	{
		if (keybinds[e_keybind.PROJECT_NEW].pressed)
			action_toolbar_new()
		
		if (keybinds[e_keybind.IMPORT_ASSET].pressed)
			action_toolbar_import_asset()
		
		if (keybinds[e_keybind.PROJECT_OPEN].pressed)
			action_toolbar_open()
		
		if (keybinds[e_keybind.PROJECT_SAVE].pressed)
			action_toolbar_save()
		
		if (keybinds[e_keybind.PROJECT_SAVE_AS].pressed)
			action_toolbar_save_as()
		
		if (keybinds[e_keybind.UNDO].pressed)
			action_toolbar_undo()
		
		if (keybinds[e_keybind.REDO].pressed)
			action_toolbar_redo()

		if (keybinds[e_keybind.BUILD_TOOL].pressed)
			action_toolbar_build_mode()
		
		if (keybinds[e_keybind.BUILD_FIRST_PERSON].pressed)
		{
			action_toolbar_build_mode()
			action_build_first_person(true, true)
			return 0
		}
		
		if (keybinds[e_keybind.PLAY].pressed)
			action_tl_play()
		
		if (keybinds[e_keybind.PLAY_STOP].pressed)
			action_tl_play(true)
		
		if (keybinds[e_keybind.PLAY_BEGINNING].pressed)
			action_tl_play_beginning()
		
		if (!timeline_playing)
		{
			if (keybinds[e_keybind.MARKER_RIGHT].pressed)
				timeline_marker_move = timeline_marker
			
			if (keybinds[e_keybind.MARKER_RIGHT].active)
				action_tl_right()
			
			if (keybinds[e_keybind.MARKER_LEFT].pressed)
				timeline_marker_move = timeline_marker
			
			if (keybinds[e_keybind.MARKER_LEFT].active)
				action_tl_left()
			
			if (keybinds[e_keybind.FRAME_PREVIOUS].pressed)
				action_tl_frame_previous()
			
			if (keybinds[e_keybind.FRAME_NEXT].pressed)
				action_tl_frame_next()
		}
		
		if (keybinds[e_keybind.RENDER_MODE].pressed)
			view_toggle_render()
		
		if (keybinds[e_keybind.CREATE_FOLDER].pressed)
			action_tl_folder()
		
		if (keybinds[e_keybind.TIMELINE_SELECT].pressed) 
		{
			if (tl_edit)
				action_tl_deselect_all()
			else
				action_tl_select_all()
		}
		
		if (keybinds[e_keybind.TIMELINE_HIDE].pressed) 
			action_tl_hide_select(true)
		
		if (keybinds[e_keybind.TIMELINE_SHOW_HIDDEN].pressed) 
			action_tl_hide_select(false)
		
		if (keybinds[e_keybind.SECONDARY_VIEW].pressed) 
			action_setting_secondary_view()
		
		if (keybinds[e_keybind.TIMELINE_DUPLICATE].pressed && tl_edit != null)
			action_tl_duplicate()
		
		if (keybinds[e_keybind.TIMELINE_DELETE].pressed && tl_edit != null)
			action_tl_remove()
		
		if (keybinds[e_keybind.KEYFRAMES_CREATE].pressed)
			action_tl_keyframes_create()
		
		if (keybinds[e_keybind.KEYFRAMES_COPY].pressed)
			tl_keyframes_copy()
		
		if (keybinds[e_keybind.KEYFRAMES_CUT].pressed)
			action_tl_keyframes_cut()
		
		if (keybinds[e_keybind.KEYFRAMES_PASTE].pressed)
			action_tl_keyframes_paste(timeline_mouse_pos)
		
		if (keybinds[e_keybind.KEYFRAMES_DELETE].pressed)
			action_tl_keyframes_remove()
		
		if (keybinds[e_keybind.KEYFRAMES_SCALE].pressed)
			action_tl_keyframes_scale_start()
		
		if (keybinds[e_keybind.PARTICLES_SPAWN].pressed)
			action_lib_pc_spawn()
		
		if (keybinds[e_keybind.PARTICLES_CLEAR].pressed)
			action_lib_pc_clear()
		
		if (setting_separate_tool_modes && keybinds[e_keybind.TOOL_SELECT].pressed)
			action_view_tool(e_view_tool.SELECT)

		if (keybinds[e_keybind.TOOL_MOVE].pressed)
			action_view_tool(e_view_tool.MOVE)

		if (keybinds[e_keybind.TOOL_ROTATE].pressed)
			action_view_tool(e_view_tool.ROTATE)

		if (keybinds[e_keybind.TOOL_BEND].pressed)
			action_view_tool(e_view_tool.BEND)

		if (keybinds[e_keybind.TOOL_SCALE].pressed)
			action_view_tool(e_view_tool.SCALE)

		if (keybinds[e_keybind.TOOL_TRANSFORM].pressed)
			action_view_tool(e_view_tool.TRANSFORM)

		if (keybinds[e_keybind.TOOL_PLACE].pressed)
			action_view_tool(e_view_tool.PLACE)

		if (keybinds[e_keybind.TRANSFORM_SPACE].pressed)
			action_view_transform_space()
		
		if (keybinds[e_keybind.SNAP].pressed)
			setting_snap = !setting_snap
	}

	if (textbox_update())
		return 0
	
	// Dragger changes
	if (!textbox_isediting)
	{
		dragger_multiplier = keyboard_check(vk_shift) ? .1 : 1
		dragger_snap = setting_snap || keyboard_check(vk_control)
	}
	else
	{
		dragger_multiplier = 1
		dragger_snap = false
	}
}

// Reuse the normal action handlers, including the existing native file pickers,
// history implementation, render controls and native animation clip library.
function action_cinematic_command_palette()
{
    if (!is_cpp() || window_state != "" || window_busy != "" || popup_current != null)
        return 0
    var selected = tl_edit != null && instance_exists(tl_edit) && !tl_edit.lock;
    var walkfile = cinematic_cycle_path("walk"), runfile = cinematic_cycle_path("run");
    var walking = walkfile != "", running = runfile != "";
    var camera = selected && tl_edit.type == e_tl_type.CAMERA;
    var cmd = motionforge_command_palette(selected,walking,running,camera);
    switch (cmd)
    {
        case "save": action_toolbar_save(); break
        case "save-as": action_toolbar_save_as(); break
        case "import": action_toolbar_import_asset(); break
        case "undo": action_toolbar_undo(); break
        case "redo": action_toolbar_redo(); break
        case "play": action_tl_play(); break
        case "marker": action_tl_marker_new(); break
        case "settings": tab_show(settings,true); break
        case "properties": tab_show(properties,true); break
        case "weather": tab_show(properties,true); properties.environment.show = true; break
        case "lighting-workspace": action_cinematic_layout(true); break
        case "animation-workspace": action_cinematic_layout(false); break
        case "missing-assets": action_cinematic_missing_assets(); break
        case "character":
            var rig = motionforge_character_preset();
            if (rig != "" && rig != "Template archive import cancelled.")
            {
                if (file_exists_lib(rig))
                    asset_load(rig)
                else
                    show_message(rig)
            }
            break
        case "world":
            if (!place_build)
                action_toolbar_build_mode()
            break
        case "audio":
            action_cinematic_workspace("audio")
            bench_show_ani_type = "show"
            bench_open = true
            bench_tab_select(e_bench_tab.SOUND)
            break
        case "render": tab_show(renderer_settings,true); break
        case "asset-workspace": action_cinematic_workspace("asset"); break
        case "audio-workspace": action_cinematic_workspace("audio"); break
        case "camera":
            if (camera)
            {
                action_cinematic_layout(false)
                tab_show(frame_editor,true)
            }
            break
        case "timeline": tab_show(timeline,true); break
        case "lumi": action_motionforge_ai_chat(); break
        case "export-image": action_toolbar_export_image(); break
        case "export-movie": action_toolbar_export_movie(); break
        case "animation":
            if (selected)
            {
                var fn = motionforge_animation_library(load_assets_startup_dir + mc_loops_directory);
                if (fn != "")
                    action_cinematic_insert_clip(fn)
            }
            break
        case "walk":
            if (walking)
                action_cinematic_cycle(walkfile)
            break
        case "run":
            if (running)
                action_cinematic_cycle(runfile)
            break
    }
}

// Keep normal integer snapping for interactive insertions. Check the
// affected tracks before passing the original clip to the history action.
function action_cinematic_insert_clip(fn)
{
    if (tl_edit == null || !instance_exists(tl_edit) || tl_edit.lock)
        return 0
    var data = json_load(fn);
    if (!ds_map_valid(data))
        return 0
    var model = value_get_real(data[?"is_model"],false);
    var tempo = value_get_real(data[?"tempo"],project_tempo);
    var duration = max(0,value_get_real(data[?"length"],0));
    var keys = data[?"keyframes"];
    if (ds_list_valid(keys))
        for (var i = 0; i < ds_list_size(keys); i++)
        {
            var key = keys[|i];
            if (ds_map_valid(key))
                duration = max(duration,value_get_real(key[?"position"],0))
        }
    ds_map_destroy(data)
    if (tempo <= 0)
        return 0
    var root = model && tl_edit.part_of != null ? tl_edit.part_of : tl_edit;
    var start = max(0,round(timeline_marker)), stop = start+ceil(duration*project_tempo/tempo);
    if (root.lock || ai_scene_has_keys(root,start,stop))
    {
        show_message("Choose an empty timeline interval to insert the clip.")
        return 0
    }
    if (model && !ds_list_valid(root.part_list))
    {
        show_message("Select a compatible model rig for this animation clip.")
        return 0
    }
    if (model)
        for (var i = 0; i < ds_list_size(root.part_list); i++)
        {
            var part = root.part_list[|i];
            if (part.lock || ai_scene_has_keys(part,start,stop))
            {
                show_message("The selected model contains occupied or locked animation tracks. No changes were made.")
                return 0
            }
        }
    var before = timeline_insert_pos;
    timeline_insert_pos = start
    action_tl_keyframes_load(fn)
    timeline_insert_pos = before
}

// One-click in-place native locomotion clips, without requiring two root
// keyframes. The existing walk/run interval-fill tools remain unchanged.
function cinematic_cycle_path(kind)
{
    if (tl_edit == null || !instance_exists(tl_edit) || tl_edit.lock)
        return ""
    var root = tl_edit.part_of != null ? tl_edit.part_of : tl_edit;
    if (root.type != e_tl_type.CHARACTER || root.lock || root.temp == null || root.temp.model_file == null)
        return ""
    var base = load_assets_startup_dir + mc_loops_directory;
    var fn = base + root.temp.model_file.name + "_" + kind + ".miframes";
    if (!file_exists_lib(fn))
        fn = base + root.temp.model_name + "_" + kind + ".miframes"
    return file_exists_lib(fn) ? fn : ""
}

function action_cinematic_cycle(fn)
{
    var root = tl_edit.part_of != null ? tl_edit.part_of : tl_edit;
    var clip = json_load(fn);
    if (!ds_map_valid(clip))
        return 0
    var duration = value_get_real(clip[?"length"],0), tempo = value_get_real(clip[?"tempo"],project_tempo);
    ds_map_destroy(clip)
    if (duration <= 0 || tempo <= 0)
        return 0
    var start = max(0,round(timeline_marker)), stop = start + ceil(duration*project_tempo/tempo);
    if (ai_scene_has_keys(root,start,stop))
    {
        show_message("Choose an empty timeline interval for the locomotion clip.")
        return 0
    }
    for (var p = 0; p < ds_list_size(root.part_list); p++)
    {
        var part = root.part_list[|p];
        if (part.lock || ai_scene_has_keys(part,start,stop))
        {
            show_message("The rig has locked parts or existing animation in this interval. No keys were changed.")
            return 0
        }
    }
    with (root)
        tl_select_single()
    var before = timeline_insert_pos;
    timeline_insert_pos = start
    action_tl_keyframes_load(fn)
    timeline_insert_pos = before
}

// Named workspace presets use the existing native docking sizes and persistence.
function action_cinematic_layout(lighting)
{
    panel_map[?"left"].size = clamp(floor(window_width*(lighting ? 0.19 : 0.21)),200,340)
    panel_map[?"right"].size = clamp(floor(window_width*(lighting ? 0.32 : 0.22)),200,540)
    panel_map[?"bottom"].size = clamp(floor(window_height*(lighting ? 0.24 : 0.38)),90,480)
    tab_show(timeline,true)
    tab_show(properties,true)
    if (lighting)
    {
        properties.environment.show = true
        tab_show(renderer_settings,true)
    }
    else if (tl_edit != null)
        tab_show(frame_editor,true)
    settings_save()
    view_changed()
}

// Asset and audio presets keep the native property/resource tree, timeline
// and normal sound authoring/undo controls. No secondary editor state.
function action_cinematic_workspace(kind)
{
    var audio = kind == "audio";
    panel_map[?"left"].size = clamp(floor(window_width * (audio ? 0.19 : 0.28)),200,460)
    panel_map[?"right"].size = clamp(floor(window_width * 0.23),200,480)
    panel_map[?"bottom"].size = clamp(floor(window_height * (audio ? 0.45 : 0.27)),90,520)
    tab_show(properties,true)
    tab_show(timeline,true)
    if (!audio)
        properties.resources.show = true
    settings_save()
    view_changed()
}

// List only real unresolved project file references. Do not select by display
// name (several rigs may have identical texture names). Keep native browsing
// and the ordinary resource replacement action.
function action_cinematic_missing_assets()
{
    if (project_folder = "")
        return 0
    var rows = "[", count = 0;
    with (obj_resource)
    {
        if (id = mc_res || filename = "" || type = e_res_type.FROM_WORLD || type = e_res_type.PACK_UNZIPPED)
            continue
        if (file_exists_lib(app.project_folder + "/" + filename))
            continue
        if (count >= 512)
            break
        if (count > 0)
            rows += ","
        count++
        rows += "{\"id\":\"" + json_string_encode(save_id_get(id)) + "\",\"path\":\"" + json_string_encode(filename) + "\"}"
    }
    rows += "]"
    var chosen = motionforge_missing_asset(rows);
    if (chosen = "")
        return 0
    var resource = save_id_find(chosen);
    if (resource == null || !instance_exists(resource))
        return 0
    var fn = "";
    with (resource)
        fn = res_load_browse()
    if (fn != "")
    {
        res_edit = resource
        action_res_replace(fn)
    }
}
