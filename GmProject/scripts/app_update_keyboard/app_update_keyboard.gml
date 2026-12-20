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
        case "frozen-glass": cinematic_open_frozen_glass(); break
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
        case "studios": action_cinematic_studio("director"); break
        case "director": action_cinematic_studio("director"); break
        case "world": action_cinematic_studio("world"); break
        case "audio": action_cinematic_studio("audio"); break
        case "assets": action_cinematic_studio("assets"); break
        case "atmosphere": action_cinematic_studio("atmosphere"); break
        case "render": action_cinematic_studio("render"); break
        case "layout": action_cinematic_studio("layout"); break
        case "inspect": action_cinematic_studio("inspect"); break
        case "locomotion": action_cinematic_studio("locomotion"); break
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

// Studio state is an explicitly bounded read-only snapshot of the native scene.
// The Qt dialog emits a request, then the GML controller re-resolves stable IDs.
function cinematic_json_text(val)
{
    return "\"" + json_string_encode(string(val)) + "\""
}

function cinematic_json_bool(val)
{
    return val ? "true" : "false"
}

function cinematic_json_add(rows, entry)
{
    return rows + (rows = "[" ? "" : ",") + entry
}

function cinematic_shot_camera(frame)
{
    // The latest-starting valid shot owns the half-open range. This rule is
    // deterministic even if someone drags ordinary marker controls into an
    // overlap. New director edits reject conflicting ranges.
    for (var i = ds_list_size(timeline_marker_list)-1; i >= 0; i--)
    {
        var mark = timeline_marker_list[|i];
        if (mark.shot_length <= 0 || mark.shot_camera_id = "" || frame < mark.pos || frame >= mark.pos+mark.shot_length)
            continue
        var camera = save_id_find(mark.shot_camera_id);
        return camera != null && instance_exists(camera) && camera.object_index = obj_timeline && camera.type = e_tl_type.CAMERA ? camera : null
    }
    return null
}

function cinematic_shot_state(mark)
{
    if (mark = null || !instance_exists(mark))
        return null
    return [mark.name,mark.pos,mark.color,mark.shot_camera_id,mark.shot_length]
}

function cinematic_shot_restore(sid,state)
{
    var mark = save_id_find(sid);
    if (state = null)
    {
        if (mark != null && instance_exists(mark) && mark.object_index = obj_marker)
            instance_destroy(mark)
        return 0
    }
    if (mark = null)
    {
        mark = new_obj(obj_marker)
        mark.save_id = sid
        ds_list_add(timeline_marker_list,mark)
    }
    if (mark.object_index != obj_marker)
        return 0
    mark.name = state[0]
    mark.pos = state[1]
    mark.color = state[2]
    mark.shot_camera_id = state[3]
    mark.shot_length = state[4]
}

function action_cinematic_shot_edit(sid = "",state = null)
{
    if (history_undo || history_redo)
    {
        var hobj = history_data;
        cinematic_shot_restore(hobj.studio_shot_sid,history_undo ? hobj.studio_shot_before : hobj.studio_shot_after)
    }
    else
    {
        var mark = save_id_find(sid);
        if (sid != "" && (mark = null || mark.object_index != obj_marker))
            return false
        if (state != null)
        {
            if (!is_array(state) || array_length(state) != 5 || state[0] = "" || state[1] < 0 || state[1]+state[4] > 1000000 || state[4] < 0)
                return false
            if (state[3] != "")
            {
                var camera = save_id_find(state[3]);
                if (camera = null || camera.object_index != obj_timeline || camera.type != e_tl_type.CAMERA || state[4] <= 0)
                    return false
                for (var i = 0; i < ds_list_size(timeline_marker_list); i++)
                {
                    var othermark = timeline_marker_list[|i];
                    if (othermark = mark || othermark.shot_length <= 0 || othermark.shot_camera_id = "")
                        continue
                    if (state[1] < othermark.pos+othermark.shot_length && othermark.pos < state[1]+state[4])
                    {
                        show_message("This shot overlaps " + othermark.name + ". Choose a non-overlapping interval.")
                        return false
                    }
                }
            }
        }
        else if (mark = null)
            return false
        var before = cinematic_shot_state(mark);
        var hobj = history_set(action_cinematic_shot_edit);
        if (sid = "")
            sid = save_id_create()
        hobj.studio_shot_sid = sid
        hobj.studio_shot_before = before
        hobj.studio_shot_after = state
        cinematic_shot_restore(sid,state)
    }
    marker_list_sort()
    app_update_animate()
    view_changed()
    return true
}

function cinematic_audio_key(sid,pos)
{
    var tl = save_id_find(sid);
    if (tl = null || !instance_exists(tl) || tl.object_index != obj_timeline || tl.type != e_tl_type.AUDIO_TRACK)
        return null
    for (var i = 0; i < ds_list_size(tl.keyframe_list); i++)
    {
        var kf = tl.keyframe_list[|i];
        if (abs(kf.position-pos) < 0.00001 && kf.value[e_value.SOUND_OBJ] != null)
            return kf
    }
    return null
}

function action_cinematic_audio_edit(sid = "",pos = 0,values = null)
{
    var kf;
    if (history_undo || history_redo)
    {
        kf = cinematic_audio_key(history_data.studio_audio_sid,history_data.studio_audio_pos)
        values = history_undo ? history_data.studio_audio_before : history_data.studio_audio_after
    }
    else
    {
        kf = cinematic_audio_key(sid,pos)
        if (kf = null || kf.timeline.lock || !kf.value[e_value.SOUND_OBJ].ready || !is_array(values) || array_length(values) != 4)
            return false
        var source = kf.value[e_value.SOUND_OBJ];
        var duration = source.sound_samples / max(1,sample_rate) / max(.5,values[1]);
        if (values[0] < 0 || values[0] > 1 || values[1] < .5 || values[1] > 2 || values[2] < 0 || values[2] >= duration || duration+values[3]-values[2] <= 0 || values[3] > 3600 || values[3] < -3600)
        {
            show_message("The clip trim would leave an invalid or empty audio interval.")
            return false
        }
        var hobj = history_set(action_cinematic_audio_edit);
        hobj.studio_audio_sid = sid
        hobj.studio_audio_pos = pos
        hobj.studio_audio_before = [kf.value[e_value.SOUND_VOLUME],kf.value[e_value.SOUND_PITCH],kf.value[e_value.SOUND_START],kf.value[e_value.SOUND_END]]
        hobj.studio_audio_after = values
    }
    if (kf = null)
        return false
    action_tl_play_break()
    kf.value[e_value.SOUND_VOLUME] = values[0]
    kf.value[e_value.SOUND_PITCH] = values[1]
    kf.value[e_value.SOUND_START] = values[2]
    kf.value[e_value.SOUND_END] = values[3]
    var track = kf.timeline;
    with (track)
    {
        keyframe_value_cache_valid = false
        tl_update_values()
    }
    tl_update_length()
    app_update_tl_edit()
    view_changed()
    return true
}

function action_cinematic_resolution(w = 1920,h = 1080)
{
    if (!history_undo && !history_redo)
    {
        var hist = history_set(action_cinematic_resolution);
        hist.studio_resolution_old = [project_video_width,project_video_height]
        hist.studio_resolution_new = [w,h]
    }
    else
    {
        var data = history_undo ? history_data.studio_resolution_old : history_data.studio_resolution_new;
        w = data[0]
        h = data[1]
    }
    project_video_width = clamp(round(w),16,8192)
    project_video_height = clamp(round(h),16,8192)
    project_video_template = find_videotemplate(project_video_width,project_video_height)
    render_world_changed()
    view_changed()
}

function cinematic_open_frozen_glass()
{
    var selectedcamera = tl_edit != null && tl_edit_amount = 1 && tl_edit.type = e_tl_type.CAMERA ? tl_edit : app;
    bench_show_ani_type = "show"
    bench_open = true
    bench_tab_select(e_bench_tab.CAMERA_EFFECT)
    action_bench_camera_effect(e_cam_fx.FROZEN_GLASS)
    bench_settings.camera_effect_camera = selectedcamera
    view_changed()
}

function cinematic_studio_snapshot(mode)
{
    var out = "{\"frame\":" + string(max(0,round(timeline_marker))) + ",\"tempo\":" + string(project_tempo);
    if (mode = "director")
    {
        var shots = "[", cameras = "[";
        for (var i = 0; i < min(2000,ds_list_size(timeline_marker_list)); i++)
        {
            var mark = timeline_marker_list[|i], camera = save_id_find(mark.shot_camera_id);
            var camname = mark.shot_camera_id = "" ? "Marker" : "Missing camera";
            if (camera != null && camera.object_index = obj_timeline && camera.type = e_tl_type.CAMERA)
                camname = camera.display_name
            shots = cinematic_json_add(shots,"{\"id\":"+cinematic_json_text(mark.save_id)+",\"name\":"+cinematic_json_text(mark.name)+",\"start\":"+string(mark.pos)+",\"end\":"+string(mark.pos+mark.shot_length)+",\"camera\":"+cinematic_json_text(mark.shot_camera_id)+",\"cameraName\":"+cinematic_json_text(camname)+"}")
        }
        with (obj_timeline)
            if (type = e_tl_type.CAMERA)
                cameras = cinematic_json_add(cameras,"{\"id\":"+cinematic_json_text(save_id)+",\"name\":"+cinematic_json_text(display_name)+"}")
        out += ",\"shots\":"+shots+"],\"cameras\":"+cameras+"]"
    }
    else if (mode = "audio")
    {
        var rows = "[", amount = 0;
        with (obj_timeline)
        {
            if (type != e_tl_type.AUDIO_TRACK)
                continue
            for (var k = 0; k < ds_list_size(keyframe_list) && amount < 2000; k++)
            {
                var kf = keyframe_list[|k], snd = kf.value[e_value.SOUND_OBJ];
                if (snd = null)
                    continue
                amount++
                rows = cinematic_json_add(rows,"{\"id\":"+cinematic_json_text(save_id)+",\"name\":"+cinematic_json_text(display_name)+",\"file\":"+cinematic_json_text(snd.filename)+",\"frame\":"+string(kf.position)+",\"length\":"+string(tl_keyframe_length(kf))+",\"volume\":"+string(kf.value[e_value.SOUND_VOLUME]*100)+",\"pitch\":"+string(kf.value[e_value.SOUND_PITCH]*100)+",\"trim\":"+string(kf.value[e_value.SOUND_START])+",\"adjust\":"+string(kf.value[e_value.SOUND_END])+",\"ready\":"+cinematic_json_bool(snd.ready)+",\"locked\":"+cinematic_json_bool(lock)+"}")
            }
        }
        out += ",\"audio\":"+rows+"]"
    }
    else if (mode = "assets")
    {
        var rows = "[", amount = 0;
        with (obj_resource)
        {
            if (amount >= 2000)
                break
            amount++
            var external = id != mc_res && filename != "" && type != e_res_type.FROM_WORLD && type != e_res_type.PACK_UNZIPPED;
            var status = !ready ? "Unavailable" : "Ready";
            if (external && !file_exists_lib(app.project_folder+"/"+filename))
                status = "Missing file"
            rows = cinematic_json_add(rows,"{\"id\":"+cinematic_json_text(save_id)+",\"name\":"+cinematic_json_text(display_name)+",\"path\":"+cinematic_json_text(filename)+",\"type\":"+cinematic_json_text(res_type_name_list[|type])+",\"status\":"+cinematic_json_text(status)+",\"uses\":"+string(count)+",\"relink\":"+cinematic_json_bool(external)+"}")
        }
        out += ",\"assets\":"+rows+"]"
    }
    else if (mode = "inspect" || mode = "atmosphere")
    {
        var rows = "[", amount = 0;
        with (obj_timeline)
        {
            if (amount >= 2000)
                break
            if (mode = "atmosphere" && !type_is_light(type))
                continue
            amount++
            rows = cinematic_json_add(rows,"{\"id\":"+cinematic_json_text(save_id)+",\"name\":"+cinematic_json_text(display_name)+",\"kind\":"+cinematic_json_text(type_name)+",\"visible\":"+cinematic_json_bool(!hide && value_inherit[e_value.VISIBLE])+",\"locked\":"+cinematic_json_bool(lock)+",\"keys\":"+string(ds_list_size(keyframe_list))+"}")
        }
        if (mode = "atmosphere")
            out += ",\"lights\":"+rows+"],\"environment\":{\"time\":"+string(env_sky_time)+",\"sun\":"+string(env_sunlight_strength*100)+",\"brightness\":"+string(env_brightness*100)+",\"fog\":"+cinematic_json_bool(env_fog_show)+",\"physical\":"+cinematic_json_bool(env_fog_physical)+",\"distance\":"+string(env_fog_distance)+",\"size\":"+string(env_fog_size)+",\"nativeWeather\":"+cinematic_json_bool(env_weather_native)+",\"snowMode\":"+string(env_snow_wind_mode)+",\"snowDirection\":"+string(env_snow_wind_direction)+",\"snowSpeed\":"+string(env_snow_wind_speed)+",\"snowActive\":"+cinematic_json_bool(weather_mode_contains(env_weather,"snow") || weather_mode_contains(env_weather,"blizzard"))+"}"
        else
            out += ",\"tracks\":"+rows+"]"
    }
    else if (mode = "render")
    {
        out += ",\"render\":{\"width\":"+string(project_video_width)+",\"height\":"+string(project_video_height)+",\"fps\":"+string(popup_exportmovie.framespersecond)+",\"region\":"+cinematic_json_bool(timeline_region_start != null)+",\"start\":"+string(timeline_region_start = null ? 0 : timeline_region_start)+",\"end\":"+string(timeline_region_end = null ? max(1,ceil(timeline_length)) : timeline_region_end)+",\"audio\":"+cinematic_json_bool(popup_exportmovie.include_audio)+"}"
    }
    else if (mode = "layout")
    {
        out += ",\"layout\":{\"left\":"+string(panel_map[?"left"].size)+",\"right\":"+string(panel_map[?"right"].size)+",\"bottom\":"+string(panel_map[?"bottom"].size)+"}"
    }
    else if (mode = "locomotion")
    {
        var name = "";
        if (tl_edit != null && instance_exists(tl_edit))
            name = tl_edit.display_name
        out += ",\"locomotion\":{\"name\":"+cinematic_json_text(name)+",\"walk\":"+cinematic_json_bool(cinematic_cycle_path("walk") != "")+",\"run\":"+cinematic_json_bool(cinematic_cycle_path("run") != "")+"}"
    }
    return out+"}"
}

// Seek using the normal animation evaluation instead of modifying an isolated preview.
function cinematic_studio_seek(frame)
{
    action_tl_play_break()
    timeline_marker = clamp(frame,0,1000000)
    app_update_animate()
    view_changed()
}

function cinematic_studio_layout_apply(row)
{
    var avail = max(320,window_width-240);
    var left = clamp(round(value_get_real(row[?"left"],250)),160,min(600,max(160,avail-160)));
    var right = clamp(round(value_get_real(row[?"right"],300)),160,min(650,max(160,avail-left)));
    var bottom = clamp(round(value_get_real(row[?"bottom"],240)),90,min(600,max(90,window_height-220)));
    panel_map[?"left"].size = left
    panel_map[?"right"].size = right
    panel_map[?"bottom"].size = bottom
    tab_show(timeline,true)
    var focus = clamp(round(value_get_real(row[?"focus"],5)),0,5);
    if (focus = 0 && tl_edit != null)
        tab_show(frame_editor,true)
    else if (focus = 1)
    {
        tab_show(properties,true)
        properties.environment.show = true
        tab_show(renderer_settings,true)
    }
    else if (focus = 2)
    {
        tab_show(properties,true)
        properties.resources.show = true
    }
    if (value_get_real(row[?"save"],false))
    {
        var saved = motionforge_studio_layout("{\"left\":"+string(left)+",\"right\":"+string(right)+",\"bottom\":"+string(bottom)+",\"focus\":"+string(focus)+"}");
        if (saved != "saved")
            show_message("The layout was applied but the custom preset could not be saved.")
    }
    settings_save()
    view_changed()
}

function cinematic_studio_world(row)
{
    // Never invent missing pack IDs. Resolve the generator's actual palette
    // against the currently active Minecraft asset registry before writing.
    var ids = ["minecraft:stone","minecraft:dirt","minecraft:grass_block"];
    var style = round(value_get_real(row[?"style"],2));
    if (style = 2)
        ids = ["minecraft:stone","minecraft:dirt","minecraft:snow_block","minecraft:spruce_log","minecraft:spruce_leaves"]
    for (var i = 0; i < array_length(ids); i++)
        if (is_undefined(mc_assets.block_id_map[?ids[i]]) || mc_assets.block_id_map[?ids[i]] = null)
        {
            show_message("Current Minecraft assets do not contain: "+ids[i])
            return false
        }
    if (!project_ensure_workspace())
        return false
    var fn = motionforge_generate_terrain(round(value_get_real(row[?"width"],48)),round(value_get_real(row[?"depth"],48)),round(value_get_real(row[?"amplitude"],7)),round(value_get_real(row[?"seed"],1)),style);
    if (file_exists_lib(fn))
        return asset_load(fn)
    show_message(fn)
    return false
}

function action_cinematic_studio(mode = "director")
{
    if (!is_cpp() || window_state != "" || window_busy != "" || popup_current != null)
        return 0
    action_tl_play_break()
    // Refresh after a mutation from the real project, not a stale dialog model.
    for (var attempt = 0; attempt < 128; attempt++)
    {
        var result = motionforge_studio_panel(mode,cinematic_studio_snapshot(mode));
        if (result = "")
            return 0
        var row = json_decode(result);
        if (!ds_map_valid(row))
            return 0
        var action = value_get_string(row[?"action"],"");
        var sid = value_get_string(row[?"id"],"");
        var changed = false, keep = false;
        switch (action)
        {
            case "switch":
                mode = value_get_string(row[?"next"],"director")
                keep = true
                break
            case "shot-save":
                var cam = value_get_string(row[?"camera"],"");
                var start = round(value_get_real(row[?"start"],0)), end = round(value_get_real(row[?"end"],start));
                var mark = save_id_find(sid), color = mark != null && mark.object_index = obj_marker ? mark.color : 0;
                changed = action_cinematic_shot_edit(sid,[string_copy(value_get_string(row[?"name"],"Shot"),1,128),start,color,cam,cam = "" ? 0 : end-start])
                keep = changed
                break
            case "shot-delete":
                changed = action_cinematic_shot_edit(sid,null)
                keep = changed
                break
            case "shot-jump":
            case "shot-export":
                var mark = save_id_find(sid);
                if (mark != null && mark.object_index = obj_marker)
                {
                    cinematic_studio_seek(mark.pos)
                    if (action = "shot-export" && mark.shot_length > 0 && cinematic_shot_camera(mark.pos) != null)
                    {
                        timeline_region_start = mark.pos
                        timeline_region_end = mark.pos+mark.shot_length
                        action_toolbar_export_movie()
                    }
                }
                break
            case "camera-move":
                var camera = save_id_find(value_get_string(row[?"camera"],""));
                if (camera != null && camera.object_index = obj_timeline && camera.type = e_tl_type.CAMERA && !camera.lock)
                {
                    cinematic_studio_seek(round(value_get_real(row[?"start"],timeline_marker)))
                    action_tl_select_single(camera)
                    action_camera_cinematic_select(clamp(round(value_get_real(row[?"preset"],0)),0,7))
                    action_camera_cinematic_duration(clamp(value_get_real(row[?"seconds"],3),.1,30),false)
                    action_camera_cinematic_distance(clamp(value_get_real(row[?"distance"],32),.01,100000),false)
                    var settings = frame_editor.camera;
                    var status = camera_cinematic_preset_status(camera,settings.cinematic_preset,round(timeline_marker),max(1,round(settings.cinematic_duration*project_tempo)));
                    if (status = "")
                        action_camera_cinematic_apply()
                    else
                        show_message(text_get(status))
                }
                break
            case "audio-edit":
                changed = action_cinematic_audio_edit(sid,value_get_real(row[?"frame"],0),[value_get_real(row[?"volume"],100)/100,value_get_real(row[?"pitch"],100)/100,value_get_real(row[?"trim"],0),value_get_real(row[?"adjust"],0)])
                keep = changed
                break
            case "audio-jump":
                var kf = cinematic_audio_key(sid,value_get_real(row[?"frame"],0));
                if (kf != null)
                {
                    cinematic_studio_seek(kf.position)
                    action_tl_keyframe_select_single(kf.timeline,kf)
                    tab_show(frame_editor,true)
                }
                break
            case "audio-library":
                bench_show_ani_type = "show"
                bench_open = true
                bench_tab_select(e_bench_tab.SOUND)
                break
            case "audio-import":
                var fn = file_dialog_open_sound();
                if (fn != "" && file_exists_lib(fn))
                    asset_load(fn)
                break
            case "asset-select":
            case "asset-relink":
                var res = save_id_find(sid);
                if (res != null && res.object_index = obj_resource)
                {
                    tab_show(properties,true)
                    properties.resources.show = true
                    action_res_list(res)
                    if (action = "asset-relink" && res != mc_res && res.filename != "" && res.type != e_res_type.FROM_WORLD && res.type != e_res_type.PACK_UNZIPPED)
                    {
                        var fn = "";
                        with (res)
                            fn = res_load_browse()
                        if (fn != "" && file_exists_lib(fn))
                            action_res_replace(fn)
                    }
                }
                break
            case "asset-import": action_toolbar_import_asset(); break
            case "world-generate": cinematic_studio_world(row); break
            case "world-import": world_import_begin(true); break
            case "world-schematic":
                var fn = file_dialog_open("Minecraft structures (*.schem;*.schematic;*.nbt;*.litematic)|*.schem;*.schematic;*.nbt;*.litematic","","","Import Minecraft structure");
                if (fn != "")
                    asset_load(fn)
                break
            case "world-build": if (!place_build) action_toolbar_build_mode(); break
            case "atmosphere":
                // Native action calls preserve animatable Environment channels
                // and normal per-property history, rather than parallel values.
                if (timeline_environment != null && timeline_environment.lock)
                    show_message("Unlock the Environment track before editing its lighting.")
                else
                {
                    action_env_sky_time(clamp(value_get_real(row[?"time"],env_sky_time),-360,360),false)
                    action_env_sunlight_strength(clamp(value_get_real(row[?"sun"],env_sunlight_strength*100),0,1000),false)
                    action_env_brightness(clamp(value_get_real(row[?"brightness"],env_brightness*100),0,400),false)
                    action_env_fog_show(value_get_real(row[?"fog"],env_fog_show))
                    action_env_fog_physical(value_get_real(row[?"physical"],env_fog_physical))
                    action_env_fog_distance(clamp(value_get_real(row[?"distance"],env_fog_distance),1,100000),false)
                    action_env_fog_size(clamp(value_get_real(row[?"size"],env_fog_size),0,100000),false)
                    app_update_animate()
                    view_changed()
                }
                break
            case "snow-wind":
                if (timeline_environment != null && timeline_environment.lock)
                    show_message("Unlock the Environment track before editing snow wind.")
                else
                {
                    var modeval = clamp(round(value_get_real(row[?"mode"],env_snow_wind_mode)),0,2);
                    var directionval = mod_fix(weather_number(value_get_real(row[?"direction"],env_snow_wind_direction),0,-360000,360000),360);
                    var speedval = weather_number(value_get_real(row[?"speed"],env_snow_wind_speed),12,0,64);
                    if (modeval != env_snow_wind_mode)
                        action_env_snow_wind_mode(modeval)
                    if (directionval != env_snow_wind_direction)
                        action_env_snow_wind_direction(directionval,false)
                    if (speedval != env_snow_wind_speed)
                        action_env_snow_wind_speed(speedval,false)
                    app_update_animate()
                    view_changed()
                    keep = true
                }
                break
            case "frozen-glass": cinematic_open_frozen_glass(); break
            case "weather": tab_show(properties,true); properties.environment.show = true; break
            case "render-settings": tab_show(renderer_settings,true); break
            case "render-configure":
                var renderers = [e_renderer.QUICK,e_renderer.STANDARD,e_renderer.REALISTIC];
                var renderer = renderers[clamp(round(value_get_real(row[?"renderer"],1)),0,2)];
                var fmt = clamp(round(value_get_real(row[?"format"],0)),0,4);
                var start = clamp(round(value_get_real(row[?"start"],0)),0,1000000), end = clamp(round(value_get_real(row[?"end"],timeline_length)),0,1000000);
                if (trial_version && renderer = e_renderer.REALISTIC)
                    renderer = e_renderer.STANDARD
                if (fmt != 4 && !value_get_real(row[?"whole"],true) && end <= start)
                    break
                action_cinematic_resolution(value_get_real(row[?"width"],1920),value_get_real(row[?"height"],1080))
                if (fmt = 4)
                {
                    popup_exportimage.renderer = renderer
                    popup_exportimage.include_hidden = value_get_real(row[?"hidden"],false)
                    action_toolbar_export_image()
                }
                else
                {
                    if (value_get_real(row[?"whole"],true))
                    {
                        timeline_region_start = null
                        timeline_region_end = null
                    }
                    else
                    {
                        timeline_region_start = start
                        timeline_region_end = end
                    }
                    var formats = ["mp4","mov","wmv","png"];
                    popup_exportmovie.format = formats[fmt]
                    popup_exportmovie.renderer = renderer
                    popup_exportmovie.frame_rate = 0
                    popup_exportmovie.framespersecond = clamp(round(value_get_real(row[?"fps"],30)),1,120)
                    popup_exportmovie.include_audio = fmt != 3 && value_get_real(row[?"audio"],true)
                    popup_exportmovie.include_hidden = value_get_real(row[?"hidden"],false)
                    action_toolbar_export_movie()
                }
                break
            case "layout-apply": cinematic_studio_layout_apply(row); break
            case "layout-restore":
                var saved = json_decode(motionforge_studio_layout(""));
                if (ds_map_valid(saved))
                {
                    cinematic_studio_layout_apply(saved)
                    ds_map_destroy(saved)
                }
                else
                    show_message("No custom workspace has been saved yet.")
                break
            case "track-visibility":
            case "track-lock":
                var tl = save_id_find(sid);
                if (tl != null && tl.object_index = obj_timeline)
                {
                    action_tl_select_single(tl)
                    if (action = "track-visibility")
                        action_tl_hide(tl)
                    else
                        action_tl_lock(tl)
                    keep = true
                }
                break
            case "inspect-track":
            case "track-focus":
                var tl = save_id_find(sid);
                if (tl != null && tl.object_index = obj_timeline)
                {
                    action_tl_select_single(tl)
                    if (action = "inspect-track")
                    {
                        app_update_tl_edit()
                        tab_show(timeline_editor,true)
                        if (tl.type != e_tl_type.AUDIO_TRACK || tl.keyframe_select != null)
                            tab_show(frame_editor,true)
                    }
                    else
                        tab_show(timeline,true)
                }
                break
            case "locomotion":
                action_cinematic_locomotion(row)
                break
        }
        ds_map_destroy(row)
        if (!keep || window_state != "" || window_busy != "" || popup_current != null)
            return 0
    }
}

// Locomotion uses actual matching installed .miframes, not generic guesses.
// Only compatible numeric transform channels are copied to the corresponding
// saved part. Other material, parenting, constraints and audio data stay intact.
function cinematic_gait_channels(part)
{
    var channels = [];
    if (part.value_type[e_value_type.TRANSFORM_POS])
        for (var axis = X; axis <= Z; axis++) array_push(channels,e_value.POS_X+axis)
    if (part.value_type[e_value_type.TRANSFORM_ROT])
        for (var axis = X; axis <= Z; axis++) array_push(channels,e_value.ROT_X+axis)
    if (part.value_type[e_value_type.TRANSFORM_SCA])
        for (var axis = X; axis <= Z; axis++) array_push(channels,e_value.SCA_X+axis)
    if (part.value_type[e_value_type.TRANSFORM_BEND])
        for (var axis = X; axis <= Z; axis++) array_push(channels,e_value.BEND_ANGLE_X+axis)
    return channels
}

function cinematic_gait_pose(part,map,channels)
{
    var pose = [];
    for (var i = 0; i < array_length(channels); i++)
    {
        var channel = channels[i], name = value_name_list[|channel];
        var val = value_get_real(map[?name],part.value_default[channel]);
        if (channel >= e_value.BEND_ANGLE_X && channel <= e_value.BEND_ANGLE_Z &&
            is_undefined(map[?name]) && !is_undefined(map[?"BEND_ANGLE"]) &&
            part.model_part != null && part.model_part.bend_axis[channel-e_value.BEND_ANGLE_X])
            val = value_get_real(map[?"BEND_ANGLE"],val)
        if (!is_real(val) || val != val || abs(val) > 10000000)
            return null
        if (channel >= e_value.BEND_ANGLE_X && channel <= e_value.BEND_ANGLE_Z)
            val = clamp(val,-180,180)
        if (channel >= e_value.SCA_X && channel <= e_value.SCA_Z)
            val = clamp(val,.001,1000)
        pose[i] = val
    }
    return pose
}

function cinematic_gait_sample(times,poses,channels,phase,period)
{
    var len = array_length(times);
    if (len = 1)
        return poses[0]
    var first = 0, second = 1, frompos = times[0], topos = times[1];
    if (phase < times[0] || phase >= times[len-1])
    {
        first = len-1
        second = 0
        frompos = times[first]
        topos = times[0]+period
        if (phase < times[0])
            phase += period
    }
    else
    {
        for (var j = 0; j < len-1; j++)
            if (phase >= times[j] && phase < times[j+1])
            {
                first = j
                second = j+1
                frompos = times[j]
                topos = times[j+1]
                break
            }
    }
    var fraction = clamp((phase-frompos)/max(.000001,topos-frompos),0,1);
    var result = [];
    for (var c = 0; c < array_length(channels); c++)
    {
        var a = poses[first][c], b = poses[second][c], channel = channels[c];
        if (channel >= e_value.ROT_X && channel <= e_value.ROT_Z)
            b = a+mod_fix(b-a+180,360)-180
        result[c] = lerp(a,b,fraction)
    }
    return result
}

function cinematic_gait_saved_values(tl)
{
    var row = [];
    for (var c = 0; c < e_value.amount; c++)
        row[c] = tl_value_get_save_id(c,tl.value[c])
    return row
}

function cinematic_gait_remove(tl,positions,before,wasanimated)
{
    with (tl)
    {
        for (var k = ds_list_size(keyframe_list)-1; k >= 0; k--)
        {
            var kf = keyframe_list[|k];
            if (array_contains(positions,kf.position))
                instance_destroy(kf)
        }
        keyframe_current = null
        keyframe_next = null
        keyframe_prev = null
        keyframe_select = null
        keyframe_select_amount = 0
        for (var k = 0; k < ds_list_size(keyframe_list); k++)
        {
            var kf = keyframe_list[|k];
            if (kf.selected)
            {
                keyframe_select = kf
                keyframe_select_amount++
            }
        }
        animated = wasanimated
        for (var c = 0; c < e_value.amount; c++)
            value[c] = tl_value_find_save_id(c,null,before[c])
    }
}

// One grouped history record for the root path and every limb pose.
function action_cinematic_gait_commit(ids = null,positions = null,rows = null,before = null,animated = null)
{
    if (history_undo || history_redo)
    {
        ids = history_data.studio_gait_ids
        positions = history_data.studio_gait_positions
        rows = history_data.studio_gait_rows
        before = history_data.studio_gait_before
        animated = history_data.studio_gait_animated
    }
    else
    {
        var hobj = history_set(action_cinematic_gait_commit);
        hobj.studio_gait_ids = ids
        hobj.studio_gait_positions = positions
        hobj.studio_gait_rows = rows
        hobj.studio_gait_before = before
        hobj.studio_gait_animated = animated
    }
    for (var i = 0; i < array_length(ids); i++)
    {
        var tl = save_id_find(ids[i]);
        if (tl = null || tl.object_index != obj_timeline)
            continue
        if (history_undo)
            cinematic_gait_remove(tl,positions[i],before[i],animated[i])
        else
            ai_scene_write_keys(tl,positions[i],rows[i])
        with (tl)
        {
            keyframe_value_cache_valid = false
            update_matrix = true
            tl_update_values()
        }
    }
    tl_update_matrix()
    tl_update_matrix(true)
    tl_update_length()
    tl_update_list()
    app_update_tl_edit()
    project_update_counts()
    view_changed()
}

function action_cinematic_locomotion(row)
{
    var kind = value_get_string(row[?"kind"],"");
    if (kind != "walk" && kind != "run")
        return false
    var fn = cinematic_cycle_path(kind);
    if (fn = "")
        return false
    var root = tl_edit.part_of != null ? tl_edit.part_of : tl_edit;
    if (root.lock || !ds_list_valid(root.part_list) || root.value[e_value.POS_TARGET] != null || root.value[e_value.PATH_OBJ] != null)
    {
        show_message("Choose an unlocked, unconstrained native character.")
        return false
    }
    var first = clamp(round(value_get_real(row[?"start"],timeline_marker)),0,1000000);
    var frames = clamp(round(value_get_real(row[?"duration"],3)*project_tempo),1,3600);
    if (first+frames > 1000000)
        return false
    var last = first+frames;
    if (ai_scene_has_keys(root,first,last))
    {
        show_message("The root already has keyframes in this interval. Choose an empty interval.")
        return false
    }
    var data = json_load(fn);
    if (!ds_map_valid(data))
        return false
    var keys = data[?"keyframes"], tempo = value_get_real(data[?"tempo"],project_tempo), period = value_get_real(data[?"length"],0);
    if (!ds_list_valid(keys) || ds_list_size(keys) <= 0 || ds_list_size(keys) > 4096 || tempo <= 0 || period <= 0)
    {
        ds_map_destroy(data)
        show_message("This native animation clip has an invalid or unsupported loop.")
        return false
    }
    var parts = [], valid = true;
    for (var k = 0; k < ds_list_size(keys); k++)
    {
        var key = keys[|k];
        if (!ds_map_valid(key))
        {
            valid = false
            break
        }
        var name = value_get_string(key[?"part_name"],"");
        if (name = "")
            continue // The root path is authored separately; preserve the rig's origin
        var part = null;
        with (root)
            part = tl_part_find(name)
        if (part = null || part.lock || ai_scene_has_keys(part,first,last))
        {
            valid = false
            break
        }
        if (!array_contains(parts,part))
            array_push(parts,part)
    }
    // IK and parent constraints can override incoming FK channels. Never
    // silently generate clips that conflict with active constraint chains.
    for (var p = 0; p < array_length(parts); p++)
        if (parts[p].value[e_value.POS_TARGET] != null || parts[p].value[e_value.ROT_TARGET] != null || parts[p].value[e_value.PATH_OBJ] != null)
            valid = false
    var step = max(1,floor(project_tempo/30));
    if (!valid || array_length(parts) = 0 || array_length(parts)*(ceil(frames/step)+1) > 6000)
    {
        ds_map_destroy(data)
        show_message("The clip does not match the rig, has locked or occupied tracks, or exceeds the safe keyframe limit.")
        return false
    }

    // Read the actual pose evaluated at the desired start frame.
    cinematic_studio_seek(first)
    var ids = [], allpos = [], allrows = [], before = [], oldanimated = [];
    for (var p = 0; p < array_length(parts); p++)
    {
        var part = parts[p], channels = cinematic_gait_channels(part), times = [], poses = [];
        if (array_length(channels) = 0)
        {
            valid = false
            break
        }
        for (var k = 0; k < ds_list_size(keys); k++)
        {
            var key = keys[|k];
            if (value_get_string(key[?"part_name"],"") != part.model_part_name)
                continue
            var t = value_get_real(key[?"position"],-1), map = key[?"values"];
            if (t < 0 || t > period+.0001 || !ds_map_valid(map))
            {
                valid = false
                break
            }
            var pose = cinematic_gait_pose(part,map,channels);
            if (pose = null)
            {
                valid = false
                break
            }
            // Native files are ordered by key position. Reject inconsistent
            // imported order rather than silently assigning an incorrect pose.
            var count = array_length(times);
            if (count > 0 && t < times[count-1])
            {
                valid = false
                break
            }
            if (count > 0 && t = times[count-1])
                poses[count-1] = pose
            else
            {
                array_push(times,t)
                array_push(poses,pose)
            }
        }
        if (!valid || array_length(times) = 0)
        {
            valid = false
            break
        }
        var positions = [], rows = [], base = cinematic_gait_saved_values(part);
        // Sample at a bounded frequency and add the exact last pose. All
        // interactive editor positions remain integral; AI decimals are separate.
        var elapsed = 0;
        while (true)
        {
            var phase = mod_fix(elapsed*tempo/max(1,project_tempo),period);
            var pose = cinematic_gait_sample(times,poses,channels,phase,period);
            var values = array_copy_1d(base);
            for (var c = 0; c < array_length(channels); c++)
                values[channels[c]] = pose[c]
            values[e_value.TRANSITION] = "linear"
            array_push(positions,first+elapsed)
            array_push(rows,values)
            if (elapsed = frames)
                break
            elapsed = min(frames,elapsed+step)
        }
        array_push(ids,save_id_get(part))
        array_push(allpos,positions)
        array_push(allrows,rows)
        array_push(before,base)
        array_push(oldanimated,part.animated)
    }
    ds_map_destroy(data)
    if (!valid)
    {
        show_message("The matching clip could not be decoded without altering unrelated channels.")
        return false
    }
    var initial = cinematic_gait_saved_values(root), final = array_copy_1d(initial);
    var travel = clamp(value_get_real(row[?"travel"],48),0,100000);
    var heading = clamp(value_get_real(row[?"heading"],0),-360,360);
    final[e_value.POS_X] += lengthdir_x(travel,heading)
    final[e_value.POS_Y] += lengthdir_y(travel,heading)
    final[e_value.TRANSITION] = "linear"
    var initialkey = array_copy_1d(initial);
    initialkey[e_value.TRANSITION] = "linear"
    array_push(ids,save_id_get(root))
    array_push(allpos,[first,last])
    array_push(allrows,[initialkey,final])
    array_push(before,initial)
    array_push(oldanimated,root.animated)
    action_cinematic_gait_commit(ids,allpos,allrows,before,oldanimated)
    return true
}
