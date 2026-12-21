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
    var cmd = motionforge_command_palette(selected,walking,running,camera,selected && weight_paint_available(tl_edit,false),tl_edit_amount >= 2 && array_length(secondary_motion_targets()) >= 2, tl_edit_amount = 1 && character_rig_for(tl_edit) != null);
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
        case "character": action_character_studio(); break
        case "character-motion": action_character_motion(); break
        case "rigging": action_rig_workspace(); break
        case "weight-paint": action_weight_paint(false); break
        case "secondary-motion": action_secondary_motion(); break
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
                if (string_pos("mf-preset:",fn) = 1)
                {
                    var preset = string_delete(fn,1,10);
                    var issue = character_preset_import(preset,save_id_get(tl_edit));
                    if (issue != "")
                        show_message(issue)
                    else
                        toast_new(e_toast.INFO,"Verified original clip inserted.")
                }
                else if (fn != "")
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
function action_cinematic_insert_clip(fn,strict = false)
{
    if (tl_edit == null || !instance_exists(tl_edit) || tl_edit.lock)
        return 0
    var data = json_load(fn);
    if (!ds_map_valid(data))
        return 0
    var model = value_get_real(data[?"is_model"],false);
    var tempo = value_get_real(data[?"tempo"],project_tempo);
    var duration = max(0,value_get_real(data[?"length"],0));
    var keys = data[?"keyframes"], issue = "";
    var root = model && tl_edit.part_of != null ? tl_edit.part_of : tl_edit;
    if (strict && (!model || root != tl_edit || asset_clip_target_for(root) = null || !ds_list_valid(keys)))
        issue = "Select the compatible player/model root before inserting the original clip."
    if (ds_list_valid(keys))
        for (var i = 0; i < ds_list_size(keys); i++)
        {
            var key = keys[|i];
            if (!ds_map_valid(key)) {if(strict) issue = "Invalid clip keyframe."; continue;}
            var at = value_get_real(key[?"position"],0);
            duration = max(duration,at)
            if (strict)
            {
                var pname = value_get_string(key[?"part_name"],"");
                var match = 0;
                if (pname != "" && ds_list_valid(root.part_list))
                    for (var n = 0; n < ds_list_size(root.part_list); n++)
                        if (root.part_list[|n].model_part_name = pname && !root.part_list[|n].lock) match++
                if (!(at >= 0 && at <= 10000000) || (pname != "" && match != 1))
                    issue = "The original clip contains a missing, locked or ambiguous model part: "+pname
            }
        }
    ds_map_destroy(data)
    if (issue != "") {show_message(issue); return false;}
    if (!(tempo > 0 && tempo <= 1000) || !(duration >= 0 && duration <= 10000000))
        return false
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
    return true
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


// A character preset wrapper is editable, serialized, and independent of
// its display name. Never identify source controls by fuzzy matching.
function character_preset_valid(preset)
{
    return is_string(preset) && array_contains(["face-feminine","lapis-feminine","lapis-masculine","cat-ears"],preset)
}

function character_preset_label(preset)
{
    switch (preset)
    {
        case "face-feminine": return "Face Model · Feminine";
        case "lapis-feminine": return "LapisFR · Feminine";
        case "lapis-masculine": return "LapisFR · Masculine";
        case "cat-ears": return "Cat Ears";
    }
    return ""
}

function character_rig_for(track)
{
    for (var depth = 0; depth < 128; depth++)
    {
        if (!instance_exists(track) || track = app || track.object_index != obj_timeline)
            return null
        if (track.type = e_tl_type.FOLDER && character_preset_valid(track.character_preset_id))
            return track
        track = track.parent
    }
    return null
}

function character_head_for(track)
{
    if (!instance_exists(track) || track = app || track.object_index != obj_timeline || track.lock ||
        character_rig_for(track) != null)
        return null
    if (track.type = e_tl_type.MODEL_PART && track.model_part != null)
        return string_lower(track.model_part_name) = "head" ? track : null
    if (track.type != e_tl_type.CHARACTER && track.type != e_tl_type.MODEL)
        return null
    if (track.part_list = null)
        return null
    var head = null;
    for (var i = 0; i < ds_list_size(track.part_list); i++)
    {
        var part = track.part_list[|i];
        if (!instance_exists(part) || part.part_of != track || part.type != e_tl_type.MODEL_PART ||
            part.model_part = null || string_lower(part.model_part_name) != "head")
            continue
        if (head != null || part.lock)
            return null
        head = part
    }
    return head
}

function character_rig_control(group,label,modelpart)
{
    var match = null;
    for (var i = 0; i < ds_list_size(project_timeline_list); i++)
    {
        var track = project_timeline_list[|i];
        if (track = group || character_rig_for(track) != group)
            continue
        var same = modelpart ? (track.type = e_tl_type.MODEL_PART && track.model_part != null && track.model_part_name = label) : track.name = label;
        if (!same)
            continue
        if (match != null || track.lock)
            return null
        // Reject locked intermediate parents too
        var parent = track.parent;
        for (var depth = 0; parent != group && depth < 128; depth++)
        {
            if (!instance_exists(parent) || parent = app || parent.lock)
                return null
            parent = parent.parent
        }
        if (parent != group)
            return null
        match = track
    }
    return match
}

// Called only inside the verified .miobject import transaction, before
// history_save_loaded and project_reset_loaded. Imported authored roots keep
// their exact local pose, individual keys, control and resource references.
function character_group_loaded(preset,head,groupid = "")
{
    var roots = [];
    with (obj_timeline)
        if (loaded && parent = app && part_of = null)
            array_add(roots,id)
    if (array_length(roots) = 0)
        return null

    var group = new_tl(e_tl_type.FOLDER);
    with (group)
    {
        if (groupid != "")
            save_id = groupid
        loaded = true
        character_preset_id = preset
        name = character_preset_label(preset)
        tree_extend = true
        // The assembly origin is the authored 8px player head pivot.
        // A different custom head can be fitted with this folder's transform.
        inherit_position = true
        inherit_rotation = true
        inherit_scale = true
        inherit_alpha = false
        inherit_color = false
        inherit_texture = false
        inherit_visibility = true
        inherit_rot_point = false
        inherit_pose = false
        if (head != null)
            tl_set_parent(head,-1,false,null,false)
        tl_value_set_vec3(e_value.POS_X,vec3(0))
        tl_value_set_vec3(e_value.POS_X,vec3(0),true)
        tl_value_set_vec3(e_value.ROT_X,vec3(0))
        tl_value_set_vec3(e_value.ROT_X,vec3(0),true)
        tl_value_set_vec3(e_value.SCA_X,vec3(1))
        tl_value_set_vec3(e_value.SCA_X,vec3(1),true)
        tl_update_display_name()
    }
    for (var i = 0; i < array_length(roots); i++)
        with (roots[i])
            tl_set_parent(group,-1,false,null,false)
    // Only the verified original helper geometry is hidden on attachment.
    // No deletion, texture substitution or changing source control offsets.
    if (head != null)
    {
        with (obj_timeline)
            if (loaded && id != group && character_rig_for(id) = group &&
                ((preset = "face-feminine" && type = e_tl_type.MODEL_PART && model_part_name = "Head (delete this if u work in modelbench)") ||
                 ((preset = "lapis-feminine" || preset = "lapis-masculine") && parent = group && name = "DELETE THIS")))
                hide = true
        head.tree_extend = true
    }
    tl_update_list()
    tl_update_length()
    app.update_matrix = true
    tl_update_matrix()
    project_update_counts()
    with (group)
        tl_select_single()
    app_update_tl_edit()
    view_changed()
    return group
}

// FC5 clips use the original Minecraft player control names. Validate the
// actual selected model (no fabricated joint mapping, no silent skipped parts).
function asset_clip_target_for(track)
{
    if (!instance_exists(track) || track = app || track.object_index != obj_timeline || track.lock ||
        (track.type != e_tl_type.MODEL && track.type != e_tl_type.CHARACTER) || !ds_list_valid(track.part_list))
        return null
    var required = ["body","head","left_arm","right_arm","left_leg","right_leg"];
    for (var k = 0; k < array_length(required); k++)
    {
        var matches = 0;
        for (var i = 0; i < ds_list_size(track.part_list); i++)
        {
            var part = track.part_list[|i];
            if (part.model_part_name = required[k] && !part.lock)
                matches++
        }
        if (matches != 1) return null
    }
    return track
}

function character_preset_import(preset,hostid = "")
{
    if (!is_string(preset)) return "Unknown asset preset.";
    var kind = motionforge_asset_preset_kind(preset);
    if (kind = "") return "Unknown asset preset.";
    var target = null;
    if (hostid != "")
    {
        if (kind = "clip")
        {
            target = asset_clip_target_for(save_id_find(hostid))
            if (target = null || tl_edit_amount != 1 || tl_edit != target)
                return "Select exactly one compatible Minecraft player/model root."
        }
        else if (kind = "rig" || preset = "new-year-hat")
        {
            target = character_head_for(save_id_find(hostid))
            if (target = null) return "Select an unlocked head or a model with exactly one Head part.";
        }
        else return "This preset is a standalone asset."
    }
    else if (kind = "clip") return "Select a compatible player/model root before inserting this animation.";

    var path = motionforge_character_preset_select(preset);
    if (!file_exists_lib(path))
        return path = "" ? "Original asset is unavailable." : path

    if (kind = "rig")
    {
        if (!character_preset_valid(preset) || !asset_load(path,preset,target = null ? "" : save_id_get(target)))
            return "Character preset import did not complete."
    }
    else if (kind = "clip")
    {
        if (!project_recovery_checkpoint("before-import") || !action_cinematic_insert_clip(path,true))
            return "Animation clip not inserted. Check the model and choose an empty timeline interval."
    }
    else if (kind = "model" && target != null)
    {
        if (!project_recovery_checkpoint("before-import") || !project_ensure_workspace() ||
            !action_res_model_load(path,save_id_get(target)))
            return "Head attachment import did not complete."
    }
    else if (!asset_load(path))
        return "Original asset import did not complete."
    if (motionforge_prisma_is_workspace(filename_dir(path)) && !array_contains(prisma_asset_sessions,filename_dir(path)))
        array_add(prisma_asset_sessions,filename_dir(path))
    return ""
}

function action_character_studio()
{
    if (!is_cpp() || window_state != "" || window_busy != "" || popup_current != null)
        return 0
    action_tl_play_break()
    var head = tl_edit_amount = 1 ? character_head_for(tl_edit) : null;
    var model = tl_edit_amount = 1 ? asset_clip_target_for(tl_edit) : null;
    var headlabel = head = null ? "" : head.display_name;
    if (head != null && headlabel = "") headlabel = "Head";
    var modellabel = model = null ? "" : model.display_name;
    if (model != null && modellabel = "") modellabel = "Selected player model";
    var answer = motionforge_character_preset(headlabel,modellabel);
    if (answer = "") return 0
    var row = json_load_from_string(answer,null);
    if (!ds_map_valid(row)) return 0
    var preset = value_get_string(row[?"preset"],""), attach = value_get_real(row[?"attach"],false);
    ds_map_destroy(row)
    var target = motionforge_asset_preset_kind(preset) = "clip" ? model : head;
    if (attach && target = null) return 0
    var issue = character_preset_import(preset,attach ? save_id_get(target) : "");
    if (issue = "") toast_new(e_toast.INFO,"Verified original asset ready. Editable through the normal timeline.")
    else show_message(issue)
}

// Turn a compact, validated semantic clip into ordinary editable keys.
// Only append to each control's existing animation; keep its exact start
// key if already authored. No other timeline is mutated on partial failure.
function character_motion_apply(group,clip,frames,strength,slot = -1)
{
    if (group = null || !instance_exists(group) || group.lock || character_rig_for(group) != group)
        return "Select an unlocked Character Studio attachment group."
    if (!is_string(clip) || !is_real(frames) || !(frames >= 4 && frames <= 600) || round(frames) != frames ||
        !is_real(strength) || !(strength > 0 && strength <= 1))
        return "Invalid character motion length or strength."
    var ancestor = group.parent;
    for (var depth = 0; ancestor != app && depth < 128; depth++)
    {
        if (!instance_exists(ancestor) || ancestor.lock)
            return "Unlock the attachment hierarchy first."
        ancestor = ancestor.parent
    }
    if (ancestor != app) return "Invalid attachment hierarchy."

    var first = timeline_marker, last = first+frames;
    if (!(first >= 0 && last <= 1000000) || round(first*10)/10 != first)
        return "Choose a valid frame for the motion."
    action_tl_play_break()
    var plan = json_load_from_string(motionforge_character_motion_plan(group.character_preset_id, save_id_get(group), clip,frames,strength,slot),null);
    if (!ds_map_valid(plan))
        return "Invalid character motion plan."
    var issue = value_get_string(plan[?"error"],""), controls = plan[?"controls"];
    if (issue = "" && (!ds_list_valid(controls) || ds_list_size(controls) = 0 || ds_list_size(controls) > 4))
        issue = "Missing character controls."
    var ids = [], allpos = [], allrows = [], before = [], animated = [];
    for (var c = 0; issue = "" && c < ds_list_size(controls); c++)
    {
        var row = controls[|c], label = value_get_string(row[?"name"],"");
        var track = character_rig_control(group,label,value_get_real(row[?"modelPart"],false));
        if (track = null)
        {
            issue = "Missing, locked or ambiguous control: "+label
            break
        }
        var property = value_get_string(row[?"channel"],"");
        var field = ai_scene_channel(track,"timeline/"+property,true);
        var mouth = property = "item.slot";
        if (mouth)
        {
            if (group.character_preset_id != "face-feminine" || track.type != e_tl_type.ITEM ||
                !track.value[e_value.CUSTOM_ITEM_SLOT])
            {
                issue = "The original mouth item sheet or its custom slot mode is unavailable."
                break
            }
            field = [e_value.ITEM_SLOT,0]
        }
        if (field = null || !is_real(track.value[field[0]]) || !array_contains([e_value.POS_X,e_value.POS_Z,e_value.BEND_ANGLE_X,e_value.BEND_ANGLE_Y,e_value.ITEM_SLOT],field[0]))
        {
            issue = "The original rig does not expose channel "+property+" on "+label
            break
        }
        var channel = field[0], bend = channel = e_value.BEND_ANGLE_X || channel = e_value.BEND_ANGLE_Y;
        if (bend && (!bend_timeline_supported(track) || !track.model_part.bend_axis[channel-e_value.BEND_ANGLE_X]))
        {
            issue = "The rig does not support that bend axis."
            break
        }
        var hasstart = false;
        for (var k = 0; k < ds_list_size(track.keyframe_list); k++)
        {
            var at = track.keyframe_list[|k].position;
            if (at > first)
            {
                issue = "Append after the last existing key on "+label+" to preserve its animation."
                break
            }
            if (at = first) hasstart = true
        }
        if (issue != "") break
        var base = cinematic_gait_saved_values(track), initial = track.value[channel], poses = [], positions = [];
        if (bend && (initial < track.model_part.bend_direction_min[channel-e_value.BEND_ANGLE_X] ||
            initial > track.model_part.bend_direction_max[channel-e_value.BEND_ANGLE_X]))
        {
            issue = "Bring "+label+" within its authored bend limits before applying motion."
            break
        }
        var samples = row[?"samples"];
        if (!ds_list_valid(samples) || ds_list_size(samples) != 5)
        {
            issue = "Invalid clip samples."
            break
        }
        for (var k = 0; k < ds_list_size(samples); k++)
        {
            var sample = samples[|k], offset = value_get_real(sample[?"frame"],-1), delta = value_get_real(sample[?"value"],0);
            if (!(offset >= 0 && offset <= frames) || round(offset) != offset ||
                !(abs(delta) <= 1000) || (k = 0 && offset != 0) || (k = 4 && offset != frames))
            {
                issue = "Clip sample exceeds its permitted range."
                break
            }
            if (offset = 0 && hasstart) continue
            // Absolute values are limited to the original mouth sheet slots.
            var absolute = value_get_real(sample[?"absolute"],false);
            if (absolute && (!mouth || delta < 0 || delta > 15 || floor(delta) != delta))
            {
                issue = "Invalid mouth sheet slot."
                break
            }
            var value = absolute ? delta : initial+delta;
            if (bend)
                value = clamp(value,track.model_part.bend_direction_min[channel-e_value.BEND_ANGLE_X],track.model_part.bend_direction_max[channel-e_value.BEND_ANGLE_X])
            if (!(abs(value) <= 100000) || (mouth && (value < 0 || value > 15 || round(value) != value)))
            {
                issue = "Invalid resulting control value."
                break
            }
            var values = array_copy_1d(base);
            values[channel] = value
            values[e_value.TRANSITION] = mouth ? "instant" : "easeinoutquad"
            array_add(positions,first+offset)
            array_add(poses,values)
        }
        if (issue != "") break
        array_add(ids,save_id_get(track))
        array_add(allpos,positions)
        array_add(allrows,poses)
        array_add(before,base)
        array_add(animated,track.animated)
    }
    ds_map_destroy(plan)
    if (issue != "") return issue
    if (array_length(ids) = 0) return "No motion controls were resolved."
    action_cinematic_gait_commit(ids,allpos,allrows,before,animated)
    return ""
}

function action_character_motion()
{
    if (!is_cpp() || window_state != "" || window_busy != "" || popup_current != null || tl_edit_amount != 1)
    {
        toast_new(e_toast.WARNING,"Select an imported Character Studio rig or one of its controls.")
        return 0
    }
    var group = character_rig_for(tl_edit);
    if (group = null || group.lock)
    {
        toast_new(e_toast.WARNING,"Select an unlocked Character Studio rig or one of its controls.")
        return 0
    }
    action_tl_play_break()
    var answer = motionforge_character_motion(group.character_preset_id,save_id_get(group),group.display_name,project_tempo);
    if (answer = "") return 0
    var row = json_load_from_string(answer,null);
    if (!ds_map_valid(row)) return 0
    var issue = character_motion_apply(group,value_get_string(row[?"clip"],""),value_get_real(row[?"frames"],0),
        value_get_real(row[?"strength"],0),value_get_real(row[?"slot"],-1));
    ds_map_destroy(row)
    if (issue != "")
        show_message(issue)
    else
        toast_new(e_toast.INFO,"Character motion keys added. Undo is available.")
}

// Native Bone Editor: the dialog exchanges stable timeline IDs and numeric
// fields, never instance pointers. Mutations use the same history/keyframes
// as the inspector, so saving, playback and rendering consume the same data.
function rig_workspace_eligible(tl)
{
    return tl != null && instance_exists(tl) && tl.object_index = obj_timeline &&
        (tl.rig_bone || tl.prisma_bone || tl.type = e_tl_type.MODEL || tl.type = e_tl_type.CHARACTER ||
        tl.type = e_tl_type.MODEL_PART || physics_timeline_eligible(tl))
}

function rig_workspace_ik_supported(tl)
{
    return bend_timeline_supported(tl) && tl.model_part.ik_supported
}

function rig_workspace_id(tl)
{
    if (tl = null || tl = app || !instance_exists(tl) || tl.object_index != obj_timeline)
        return ""
    return string(save_id_get(tl))
}

function rig_workspace_channels()
{
    return [e_value.POS_X,e_value.POS_Y,e_value.POS_Z,e_value.ROT_X,e_value.ROT_Y,e_value.ROT_Z,
        e_value.SCA_X,e_value.SCA_Y,e_value.SCA_Z,e_value.BEND_ANGLE_X,e_value.BEND_ANGLE_Y,e_value.BEND_ANGLE_Z]
}

function rig_workspace_channel_enabled(tl,index)
{
    if (index < 3) return tl.value_type[e_value_type.TRANSFORM_POS]
    if (index < 6) return tl.value_type[e_value_type.TRANSFORM_ROT]
    if (index < 9) return tl.value_type[e_value_type.TRANSFORM_SCA]
    return bend_timeline_supported(tl) && tl.model_part.bend_axis[index-9]
}

function rig_workspace_members(tl)
{
    if (!rig_workspace_eligible(tl))
        return []
    var root = tl.prisma_bone && tl.part_of != null ? tl.part_of : bend_model_root(tl);
    var rigidroot = rigid_bone_root(tl);
    var joints = [tl];
    if (root != null && !array_contains(joints,root))
        array_add(joints,root)
    if (root != null && root.part_list != null)
        for (var i = 0; i < ds_list_size(root.part_list) && array_length(joints) < 512; i++)
        {
            var part = root.part_list[|i];
            if (rig_workspace_eligible(part) && !array_contains(joints,part))
                array_add(joints,part)
        }
    if (rigidroot != null)
        for (var i = 0; i < ds_list_size(project_timeline_list) && array_length(joints) < 512; i++)
        {
            var part = project_timeline_list[|i];
            if (rig_workspace_eligible(part) && part.rig_bone && rigid_bone_root(part) = rigidroot && !array_contains(joints,part))
                array_add(joints,part)
        }
    return joints
}

function rig_workspace_json_vector(values)
{
    var result = "[";
    for (var i = 0; i < array_length(values); i++)
    {
        if (i > 0) result += ","
        var val = values[i];
        result += string_format(is_real(val) && abs(val) <= 16000000 ? val : 0,0,9)
    }
    return result + "]"
}

// Only explicit authored bones and imported source skeleton joints participate.
// A partial chain stops at its selected root; imported topology is never edited.
function rig_workspace_chain(tip,limit = 32)
{
    var chain = [], joint = tip;
    while (joint != app && joint != null && instance_exists(joint) && (joint.rig_bone || joint.prisma_bone) && array_length(chain) < limit)
    {
        if (joint.lock || !joint.inherit_rotation || !joint.inherit_position || !joint.inherit_scale ||
            !joint.value_type[e_value_type.TRANSFORM_ROT] || !joint.value_type[e_value_type.TRANSFORM_POS] ||
            (joint.part_of != null && !joint.prisma_bone) ||
            joint.value[e_value.PATH_OBJ] != null || joint.value[e_value.POS_TARGET] != null ||
            joint.value[e_value.ROT_TARGET] != null || joint.value[e_value.SCALE_TARGET] != null ||
            joint.value[e_value.LOOK_AT_TARGET] != null || joint.value[e_value.MODIFIER_SHAKE] ||
            abs(joint.value[e_value.SCA_X]-1) > .00001 || abs(joint.value[e_value.SCA_Y]-1) > .00001 ||
            abs(joint.value[e_value.SCA_Z]-1) > .00001 || array_contains(chain,joint))
            break
        array_push(chain,joint)
        joint = joint.parent
    }
    return chain
}

function rig_workspace_basis(mat)
{
    return "["+physics_json_vec(vec3(mat[0],mat[1],mat[2]))+","+
        physics_json_vec(vec3(mat[4],mat[5],mat[6]))+","+
        physics_json_vec(vec3(mat[8],mat[9],mat[10]))+"]"
}

// Calculate transient local Euler rotations, validating native matrix conventions
// before returning any result. The same solver is used by live IK and pose bake.
function rig_workspace_solve_chain(chain,target,pole,blend)
{
    var count = array_length(chain), root = chain[count-1];
    // Reject host transforms with scaling/shear/reflection. The solver works
    // in the root-parent coordinate frame and uses unit local rigid transforms.
    var host = root.matrix_parent, bx = vec3(host[0],host[1],host[2]), by = vec3(host[4],host[5],host[6]), bz = vec3(host[8],host[9],host[10]);
    var scale = vec3_length(bx);
    if (!(scale > .000001 && scale < 1000000))
        return []
    bx = vec3_mul(bx,1/scale)
    by = vec3_mul(by,1/scale)
    bz = vec3_mul(bz,1/scale)
    if (abs(vec3_length(by)-1) > .00001 || abs(vec3_length(bz)-1) > .00001 ||
        abs(vec3_dot(bx,by)) > .00001 || abs(vec3_dot(bx,bz)) > .00001 || abs(vec3_dot(by,bz)) > .00001 ||
        vec3_dot(vec3_cross(bx,by),bz) < .99999)
        return []
    var inverse = matrix_inverse_ext(host), request = "{\"op\":\"ik_matrix_chain\",\"blend\":"+string(blend)+",\"target\":"+
        physics_json_vec(point3D_mul_matrix(target.world_pos,inverse));
    if (pole != null)
        request += ",\"pole\":"+physics_json_vec(point3D_mul_matrix(pole.world_pos,inverse))
    request += ",\"joints\":["
    for (var i = count-1; i >= 0; i--)
    {
        var joint = chain[i];
        var pos = vec3(joint.value[e_value.POS_X],joint.value[e_value.POS_Y],joint.value[e_value.POS_Z]);
        var rot = vec3(joint.value[e_value.ROT_X],joint.value[e_value.ROT_Y],joint.value[e_value.ROT_Z]);
        // Verify local transforms reproduce the actual evaluated scene basis.
        var parentmat = (i = count-1) ? host : chain[i+1].matrix;
        var world = matrix_multiply(matrix_create(pos,rot,vec3(1)),parentmat);
        for (var entry = 0; entry < 16; entry++)
            if (!(abs(world[entry]-joint.matrix[entry]) < .0001))
                return []
        if (i < count-1) request += ","
        request += "{\"position\":"+physics_json_vec(pos)+",\"basis\":"+rig_workspace_basis(matrix_create(vec3(0),rot,vec3(1)))+",\"limitDegrees\":"+string_format(clamp(joint.rig_ik_limit,0,180),0,5)+"}"
    }
    var response = json_load_from_string(motionforge_rig_evaluate(request+"]}"),null);
    if (!ds_map_valid(response))
        return []
    var matrices = response[?"bases"], pending = [], valid = value_get_real(response[?"ok"],false);
    if (!ds_list_valid(matrices) || ds_list_size(matrices) != count) valid = false
    for (var i = 0; i < count-1 && valid; i++)
    {
        var joint = chain[count-1-i], basis = matrices[|i], mat = matrix_copy(MAT_IDENTITY);
        if (!ds_list_valid(basis) || ds_list_size(basis) != 3) { valid = false; break; }
        for (var col = 0; col < 3 && valid; col++)
        {
            var column = basis[|col];
            if (!ds_list_valid(column) || ds_list_size(column) != 3) { valid = false; break; }
            for (var axis = 0; axis < 3; axis++)
            {
                var val = column[|axis];
                if (!is_real(val) || !(abs(val) <= 1.00001)) { valid = false; break; }
                mat[col*4+axis] = val
            }
        }
        if (!valid) break
        var rot = matrix_rotation_global(mat), checkmat = matrix_create(vec3(0),rot,vec3(1));
        // Euler convention/singular cases are validated against the actual
        // native matrix constructor before touching any project data.
        for (var col = 0; col < 3; col++)
            for (var axis = 0; axis < 3; axis++)
                if (!(abs(checkmat[col*4+axis]-mat[col*4+axis]) < .0001)) valid = false
        if (!valid) break
        array_push(pending,[rot[0],rot[1],rot[2]])
    }
    var error = value_get_real(response[?"tipError"],0);
    ds_map_destroy(response)
    if (!valid || array_length(pending) != count-1)
        return []
    return [pending,error]
}

// This is a per-joint FK-relative rotation cone, not a baked Euler clamp.
function action_rig_ik_limit(sid = "",limit = 180)
{
    var joint, next;
    if (history_undo || history_redo)
    {
        joint = save_id_find(history_data.rig_limit_sid)
        next = history_undo ? history_data.rig_limit_before : history_data.rig_limit_after
    }
    else
    {
        joint = save_id_find(sid)
        if (!instance_exists(joint) || joint.lock || !(joint.rig_bone || joint.prisma_bone) || !(limit >= 0 && limit <= 180))
            return false
        if (joint.rig_ik_limit = limit) return false
        var hist = history_set(action_rig_ik_limit);
        hist.rig_limit_sid = sid
        hist.rig_limit_before = joint.rig_ik_limit
        hist.rig_limit_after = limit
        next = limit
    }
    if (!instance_exists(joint)) return false
    joint.rig_ik_limit = next
    joint.update_matrix = true
    physics_bake_refresh(timeline_marker)
    return true
}

function rig_live_apply(row)
{
    if (!rig_workspace_playhead_editable())
        return false
    if (!(tl_edit.rig_bone || tl_edit.prisma_bone)) return false
    var maxchain = array_length(rig_workspace_chain(tl_edit));
    var depth = value_get_real(row[?"depth"],0);
    var targetid = value_get_string(row[?"target"],""), poleid = value_get_string(row[?"pole"],"");
    var target = targetid = "" ? null : save_id_find(targetid), pole = poleid = "" ? null : save_id_find(poleid);
    var blend = value_get_real(row[?"blend"],-1);
    if (!(blend >= 0 && blend <= 1)) return false
    if (targetid = "" || (blend = 0 && maxchain < 2))
    {
        tl_value_set_start(rig_live_apply,false)
        tl_value_set(e_value.IK_TARGET,null,false)
        tl_value_set(e_value.IK_TARGET_ANGLE,null,false)
        tl_value_set(e_value.IK_BLEND,0,false)
        tl_value_set_done()
        return true
    }
    if (maxchain < 2 || depth < 2 || depth > maxchain || round(depth) != depth)
        return false
    var chain = rig_workspace_chain(tl_edit,depth), root = chain[depth-1];
    if ((targetid != "" && !instance_exists(target)) || (poleid != "" && !instance_exists(pole)) ||
        !rig_workspace_valid_target(root,target) || !rig_workspace_valid_target(root,pole) ||
        (target != null && target = pole))
        return false
    tl_value_set_start(rig_live_apply,false)
    tl_value_set(e_value.IK_TARGET,target,false)
    tl_value_set(e_value.IK_TARGET_ANGLE,pole,false)
    tl_value_set(e_value.IK_BLEND,target = null ? 0 : blend,false)
    // For rigid chains only this otherwise unused numeric channel stores joint count.
    tl_value_set(e_value.IK_ANGLE_OFFSET,depth,false)
    tl_value_set_done()
    return true
}

// Targets must be outside every active chain subtree and be independently
// animated. Unsupported procedural/copy dependencies fail closed to authored FK.
function rig_live_plain_target(target)
{
    if (target = null) return true
    for (var depth = 0; depth < 1024; depth++)
    {
        if (target = app) return true
        if (target = null || !instance_exists(target)) return false
        if (target.value[e_value.PATH_OBJ] != null || target.value[e_value.POS_TARGET] != null ||
            target.value[e_value.ROT_TARGET] != null || target.value[e_value.SCALE_TARGET] != null ||
            target.value[e_value.LOOK_AT_TARGET] != null || target.value[e_value.IK_TARGET] != null ||
            target.value[e_value.BEND_IK_TARGET] != null || target.value[e_value.MODIFIER_SHAKE])
            return false
        target = target.parent
    }
    return false
}

function rig_live_evaluate(usepaths)
{
    var jobs = [], roots = [], n = ds_list_size(project_timeline_list);
    for (var i = 0; i < n; i++)
    {
        var tip = project_timeline_list[|i];
        if (!(tip.rig_bone || tip.prisma_bone)) continue
        tip.rig_live_status = ""
        if (tip.value[e_value.IK_TARGET] = null || tip.value[e_value.IK_BLEND] <= 0) continue
        var depth = clamp(round(tip.value[e_value.IK_ANGLE_OFFSET]),2,32);
        var chain = rig_workspace_chain(tip,depth);
        if (array_length(chain) != depth || array_length(jobs) >= 32)
        {
            tip.rig_live_status = "Chain unavailable or live solver budget exceeded; FK shown."
            continue
        }
        array_push(roots,chain[depth-1])
        array_push(jobs,[tip,chain,tip.value[e_value.IK_TARGET],tip.value[e_value.IK_TARGET_ANGLE]])
    }
    var changed = false;
    for (var i = 0; i < array_length(jobs); i++)
    {
        var job = jobs[i], tip = job[0], chain = job[1], target = job[2], pole = job[3];
        var root = roots[i], safe = rig_workspace_valid_target(root,target) && rig_workspace_valid_target(root,pole) &&
            target != pole && rig_live_plain_target(target) && rig_live_plain_target(pole);
        for (var j = 0; j < array_length(roots) && safe; j++)
        {
            if (i != j && (!ik_target_independent(roots[j],root) || !ik_target_independent(root,roots[j]))) safe = false
            if (!ik_target_independent(roots[j],target) || !ik_target_independent(roots[j],pole)) safe = false
        }
        if (!safe)
        {
            tip.rig_live_status = "Overlapping chains or dependent targets; FK shown."
            continue
        }
        var solved = rig_workspace_solve_chain(chain,target,pole,clamp(tip.value[e_value.IK_BLEND],0,1));
        if (array_length(solved) != 2)
        {
            tip.rig_live_status = "Unsupported transform or degenerate link; FK shown."
            continue
        }
        var rotations = solved[0], count = array_length(chain);
        for (var j = 0; j < count-1; j++)
        {
            var joint = chain[count-1-j];
            joint.rig_live_rotation = rotations[j]
            joint.update_matrix = true
        }
        tip.rig_live_status = "Live IK · tip distance "+string_format(solved[1],0,3)
        changed = true
    }
    if (changed)
        tl_update_matrix(usepaths,false)
}

function rig_workspace_apply_chain(row)
{
    if (!rig_workspace_playhead_editable() || timeline_marker != round(timeline_marker))
        return false
    var tip = tl_edit, depth = value_get_real(row[?"depth"],0);
    if (depth < 2 || depth > 32 || round(depth) != depth) return false
    var chain = rig_workspace_chain(tip,depth), count = array_length(chain);
    if (count != depth)
        return false
    var target = save_id_find(value_get_string(row[?"target"],""));
    var poleid = value_get_string(row[?"pole"],""), pole = poleid = "" ? null : save_id_find(poleid);
    var blend = value_get_real(row[?"blend"],-1), root = chain[count-1];
    if (target = null || !instance_exists(target) || !rig_workspace_valid_target(root,target) ||
        (poleid != "" && (pole = null || !instance_exists(pole) || !rig_workspace_valid_target(root,pole))) ||
        target = pole || !(blend > 0 && blend <= 1))
        return false
    if (tip.value[e_value.IK_TARGET] != null && tip.value[e_value.IK_BLEND] > 0)
        return false
    var solved = rig_workspace_solve_chain(chain,target,pole,blend);
    if (array_length(solved) != 2)
        return false
    var pending = [], marker = timeline_marker, frame = max(0,round(marker));
    for (var i = 0; i < count-1; i++)
    {
        var joint = chain[count-1-i], rot = solved[0][i];
        with (joint)
        {
            var before = physics_keyframes_capture(), entries = [], inserted = false;
            var values = array_copy_1d(before[1]);
            for (var axis = 0; axis < 3; axis++)
                values[e_value.ROT_X+axis] = rot[axis]
            // Preserve every non-rotation channel and existing key outside
            // the playhead. Unanimated bones remain unanimated.
            for (var k = 0; k < array_length(before[2]); k++)
            {
                var old = before[2][k];
                if (before[0] && !inserted && old[0] >= frame)
                {
                    if (old[0] = frame)
                    {
                        var updated = array_copy_1d(old[2]);
                        for (var axis = 0; axis < 3; axis++) updated[e_value.ROT_X+axis] = rot[axis]
                        array_push(entries,[frame,old[1],updated])
                        inserted = true
                        continue
                    }
                    array_push(entries,[frame,false,values])
                    inserted = true
                }
                array_push(entries,old)
            }
            if (before[0] && !inserted) array_push(entries,[frame,false,values])
            array_push(pending,[save_id,before,[before[0],values,entries]])
        }
    }
    var error = solved[1];
    if (array_length(pending) != count-1)
        return false
    var hobj = history_set(action_tl_physics_bake);
    hobj.physics_bake_ids = []
    hobj.physics_bake_before = []
    hobj.physics_bake_after = []
    for (var i = 0; i < array_length(pending); i++)
    {
        var edit = pending[i];
        array_push(hobj.physics_bake_ids,edit[0])
        array_push(hobj.physics_bake_before,edit[1])
        array_push(hobj.physics_bake_after,edit[2])
        with (save_id_find(edit[0])) physics_keyframes_apply(edit[2])
    }
    physics_bake_refresh(marker)
    toast_new(e_toast.INFO,"Rigid chain pose applied; tip distance "+string_format(error,0,3)+". Undo is available.")
    return true
}

function rig_workspace_snapshot(tl)
{
    var joints = rig_workspace_members(tl);
    var rows = "[", targets = "[", channels = rig_workspace_channels();
    for (var i = 0; i < array_length(joints); i++)
    {
        var joint = joints[i];
        var bend = bend_timeline_supported(joint), ik = rig_workspace_ik_supported(joint);
        var chain = rig_workspace_chain(joint), chainLength = array_length(chain);
        var pose = [], flags = "[", minval = [-180,-180,-180], maxval = [180,180,180];
        for (var c = 0; c < array_length(channels); c++)
        {
            var supported = rig_workspace_channel_enabled(joint,c);
            array_add(pose,supported ? joint.value[channels[c]] : (c >= 6 && c < 9 ? 1 : 0))
            if (c > 0) flags += ","
            flags += cinematic_json_bool(supported)
        }
        flags += "]"
        if (bend)
        {
            minval = joint.model_part.bend_direction_min
            maxval = joint.model_part.bend_direction_max
        }
        if (i > 0) rows += ","
        rows += "{\"id\":"+cinematic_json_text(rig_workspace_id(joint))+",\"name\":"+cinematic_json_text(string_copy(joint.display_name,1,128))+
            ",\"parent\":"+cinematic_json_text(rig_workspace_id(joint.parent))+",\"kind\":"+cinematic_json_text(joint.rig_bone ? "Rigid bone" : (joint.prisma_bone ? "Imported skin joint" : (bend ? "Bend joint" : (joint.type = e_tl_type.MODEL_PART ? "Model part" : "Model root"))))+
            ",\"rigid\":"+cinematic_json_bool(joint.rig_bone)+",\"locked\":"+cinematic_json_bool(joint.lock)+
            ",\"canWrap\":"+cinematic_json_bool(joint.part_of = null && !joint.rig_bone)+",\"leaf\":"+cinematic_json_bool(ds_list_size(joint.tree_list) = 0)+
            ",\"hasRest\":"+cinematic_json_bool(joint.rig_bone && array_length(joint.rig_rest_pose) = 9)+
            ",\"canDuplicate\":"+cinematic_json_bool(joint.rig_bone && rigid_bone_branch_copyable(joint))+
            ",\"pose\":"+rig_workspace_json_vector(pose)+",\"channels\":"+flags+
            ",\"bendMin\":"+rig_workspace_json_vector(minval)+",\"bendMax\":"+rig_workspace_json_vector(maxval)+
            ",\"ikLimit\":"+string_format(clamp(joint.rig_ik_limit,0,180),0,5)+",\"chainLength\":"+string(chainLength)+",\"chainTagged\":"+cinematic_json_bool(joint.rig_bone || joint.prisma_bone)+",\"chainDepth\":"+string(clamp(round(joint.value[e_value.IK_ANGLE_OFFSET]),2,max(2,chainLength)))+",\"liveStatus\":"+cinematic_json_text(joint.rig_live_status)+",\"chainRoot\":"+cinematic_json_text(chainLength>0 ? rig_workspace_id(chain[chainLength-1]) : "")+",\"ik\":"+cinematic_json_bool(ik)+",\"ikTarget\":"+cinematic_json_text((ik || joint.rig_bone || joint.prisma_bone) ? rig_workspace_id(joint.value[e_value.IK_TARGET]) : "")+
            ",\"poleTarget\":"+cinematic_json_text((ik || joint.rig_bone || joint.prisma_bone) ? rig_workspace_id(joint.value[e_value.IK_TARGET_ANGLE]) : "")+
            ",\"ikBlend\":"+string((ik || joint.rig_bone || joint.prisma_bone) ? joint.value[e_value.IK_BLEND] : 0)+",\"poleOffset\":"+string(ik ? joint.value[e_value.IK_ANGLE_OFFSET] : 0)+"}"
    }
    // Include real parent paths for cycle checks even for non-transform tracks.
    for (var i = 0; i < min(2048,ds_list_size(project_timeline_list)); i++)
    {
        var target = project_timeline_list[|i];
        if (i > 0) targets += ","
        targets += "{\"id\":"+cinematic_json_text(rig_workspace_id(target))+",\"parent\":"+cinematic_json_text(rig_workspace_id(target.parent))+
            ",\"name\":"+cinematic_json_text(string_copy(target.display_name,1,128))+",\"eligible\":"+cinematic_json_bool(target.value_type[e_value_type.TRANSFORM_POS])+"}"
    }
    return "{\"selected\":"+cinematic_json_text(rig_workspace_id(tl))+",\"frame\":"+string(timeline_marker)+",\"joints\":"+rows+"],\"targets\":"+targets+"]}"
}

function rig_workspace_valid_target(source,target)
{
    return target = null || (instance_exists(target) && target.object_index = obj_timeline &&
        target.value_type[e_value_type.TRANSFORM_POS] && ik_target_independent(source,target))
}

function rig_workspace_playhead_editable()
{
    if (tl_edit = null || tl_edit.lock || tl_edit_amount != 1)
        return false
    for (var i = 0; i < ds_list_size(project_timeline_list); i++)
    {
        var joint = project_timeline_list[|i];
        if (joint.keyframe_select != null || (joint.selected && joint != tl_edit))
            return false
    }
    return true
}

function rig_workspace_apply_pose(row)
{
    var values = row[?"pose"];
    if (!ds_list_valid(values) || ds_list_size(values) != 12 || !rig_workspace_playhead_editable())
        return false
    for (var i = 0; i < 12; i++)
    {
        var val = values[|i];
        if (!is_real(val) || !(abs(val) <= 16000000))
            return false
    }
    var channels = rig_workspace_channels();
    tl_value_set_start(rig_workspace_apply_pose,false)
    for (var i = 0; i < 12; i++)
        if (rig_workspace_channel_enabled(tl_edit,i))
            tl_value_set(channels[i],tl_value_clamp(channels[i],values[|i]),false)
    tl_value_set_done()
    return true
}

function rig_workspace_apply_ik(row)
{
    if (!rig_workspace_ik_supported(tl_edit) || !rig_workspace_playhead_editable())
        return false
    var targetid = value_get_string(row[?"target"],""), poleid = value_get_string(row[?"pole"],"");
    var target = targetid = "" ? null : save_id_find(targetid);
    var pole = poleid = "" ? null : save_id_find(poleid);
    var blend = value_get_real(row[?"blend"],-1), offset = value_get_real(row[?"offset"],0);
    if ((targetid != "" && !instance_exists(target)) || (poleid != "" && !instance_exists(pole)) ||
        !rig_workspace_valid_target(tl_edit,target) || !rig_workspace_valid_target(tl_edit,pole) ||
        (target != null && target = pole) || !(blend >= 0 && blend <= 1) || !(abs(offset) <= 36000))
        return false
    tl_value_set_start(rig_workspace_apply_ik,false)
    tl_value_set(e_value.IK_TARGET,target,false)
    tl_value_set(e_value.IK_TARGET_ANGLE,pole,false)
    tl_value_set(e_value.IK_BLEND,target = null ? 0 : blend,false)
    tl_value_set(e_value.IK_ANGLE_OFFSET,offset,false)
    tl_value_set_done()
    return true
}

function action_rig_workspace()
{
    if (!is_cpp() || window_state != "" || window_busy != "" || popup_current != null || !rig_workspace_eligible(tl_edit))
        return 0
    action_tl_play_break()
    for (var attempt = 0; attempt < 128; attempt++)
    {
        var answer = motionforge_rig_workspace(rig_workspace_snapshot(tl_edit));
        if (answer = "") return 0
        var row = json_decode(answer);
        if (!ds_map_valid(row)) return 0
        var cmd = value_get_string(row[?"action"],"");
        var joint = save_id_find(value_get_string(row[?"id"],""));
        var allowed = rig_workspace_members(tl_edit);
        if (!rig_workspace_eligible(joint) || !array_contains(allowed,joint))
        {
            ds_map_destroy(row)
            return 0
        }
        action_tl_select_single(joint)
        if (cmd = "select")
        {
            ds_map_destroy(row)
            tab_show(timeline_editor,true)
            tab_show(frame_editor,true)
            return 0
        }
        var valid = tl_edit = joint && !tl_edit.lock && tl_edit_amount = 1;
        if (valid)
        {
            switch (cmd)
            {
                case "pose": valid = rig_workspace_apply_pose(row); break
                case "ik": valid = rig_workspace_apply_ik(row); break
                case "chain": valid = rig_workspace_apply_chain(row); break
                case "livechain": valid = rig_live_apply(row); break
                case "jointlimit": valid = action_rig_ik_limit(joint.save_id,value_get_real(row[?"limit"],-1)); break
                case "rename":
                    var name = value_get_string(row[?"name"],"");
                    valid = string_length(name) > 0 && string_length(name) <= 128;
                    if (valid) action_tl_name(name)
                    break
                case "wrap":
                    valid = joint.part_of = null && !joint.rig_bone;
                    if (valid) action_tl_folder(1)
                    break
                case "child":
                    valid = joint.rig_bone;
                    if (valid) action_tl_folder(2)
                    break
                case "capture":
                    valid = rigid_bone_editable();
                    if (valid) action_rigid_bone_capture()
                    break
                case "restore":
                    valid = rigid_bone_pose_editable() && array_length(joint.rig_rest_pose) = 9;
                    if (valid) action_rigid_bone_restore()
                    break
                case "mirror":
                    valid = rigid_bone_pose_editable();
                    if (valid) action_rigid_bone_mirror_x()
                    break
                case "duplicate":
                    valid = rigid_bone_editable() && rigid_bone_branch_copyable(joint);
                    if (valid) action_rigid_bone_duplicate_branch()
                    break
                case "delete":
                    valid = rigid_bone_editable() && ds_list_size(joint.tree_list) = 0;
                    if (valid) action_rigid_bone_delete_leaf()
                    break
                case "parent":
                    var parentid = value_get_string(row[?"parent"],"");
                    var parent = parentid = "" ? null : save_id_find(parentid);
                    valid = joint.rig_bone && (parentid = "" || (instance_exists(parent) && parent.rig_bone &&
                        !parent.lock && array_contains(allowed,parent) && ik_target_independent(joint,parent)));
                    if (valid)
                    {
                        action_tl_parent(parent,0)
                        app_update_tl_edit()
                    }
                    break
                default: valid = false; break
            }
        }
        ds_map_destroy(row)
        if (!valid) toast_new(e_toast.WARNING, "Rig change was not applied: unavailable, locked, or invalid target.")
        if (!rig_workspace_eligible(tl_edit) || window_state != "" || window_busy != "" || popup_current != null)
            return 0
    }
}


// Imported skinned geometry is edited per instance. Rigid model-part rigs keep
// their authored attachment transforms, without fabricated vertex weights.
function weight_paint_bone_names(shape)
{
    var names = "[";
    for (var b = 0; b < array_length(shape.mesh_skin_bones); b++)
    {
        if (b > 0)
            names += ","
        names += cinematic_json_text(shape.mesh_skin_bones[b])
    }
    return names + "]"
}

function weight_paint_find_override(track,slot)
{
    for (var i = 0; i < array_length(track.model_skin_overrides); i++)
    {
        var entry = track.model_skin_overrides[i];
        if (entry[0] = slot)
            return entry[1]
    }
    return ""
}

function weight_paint_payload_valid(payload)
{
    return is_string(payload) && string_length(payload) >= 70 && string_length(payload) <= 2721000 && string_copy(payload,1,5) = "MFW1:"
}

function weight_paint_load_overrides(data)
{
    var entries = [], total = 0;
    if (!ds_list_valid(data))
        return entries
    for (var i = 0; i < min(32,ds_list_size(data)); i++)
    {
        var record = data[|i];
        if (!ds_list_valid(record) || ds_list_size(record) != 2)
            continue
        var slot = record[|0], payload = record[|1];
        if (!is_real(slot) || slot < 0 || slot > 1023 || floor(slot) != slot || !weight_paint_payload_valid(payload))
            continue
        var found = false;
        for (var j = 0; j < array_length(entries); j++)
            if (entries[j][0] = slot)
                found = true
        if (found || total + string_length(payload) > 8000000)
            continue
        total += string_length(payload)
        array_push(entries,[slot,payload])
    }
    return entries
}

function weight_paint_shape(track,slot)
{
    if (!instance_exists(track) || track.object_index != obj_timeline || track.lock || track.part_of = null || track.model_part = null ||
        track.model_part.shape_list = null || slot < 0 || slot >= ds_list_size(track.model_part.shape_list) || slot > 1023)
        return null
    var shape = track.model_part.shape_list[|slot];
    if (shape.type != "motionforge_mesh" || array_length(shape.mesh_skin_bones) = 0 ||
        array_length(shape.mesh_skin_bones) > 4096 || array_length(shape.mesh_skin_weights) < 3 ||
        array_length(shape.mesh_skin_weights) > 120000)
        return null
    return shape
}

function weight_paint_candidates(selected,reset,first = false)
{
    var entries = [];
    if (!instance_exists(selected) || selected.lock)
        return entries
    var root = selected.part_of != null ? selected.part_of : selected;
    if (!instance_exists(root) || root.lock)
        return entries
    var count = root.part_list = null ? 0 : min(4096,ds_list_size(root.part_list));
    for (var t = -1; t < count; t++)
    {
        var track = t < 0 ? selected : root.part_list[|t];
        if (!instance_exists(track) || track.lock || (t >= 0 && track = selected))
            continue
        if (reset)
        {
            // Reset also works if the original source slot has disappeared.
            for (var q = 0; q < array_length(track.model_skin_overrides); q++)
            {
                array_push(entries,[track,track.model_skin_overrides[q][0]])
                if (first || array_length(entries) >= 512)
                    return entries
            }
        }
        else if (track.model_part != null && track.model_part.shape_list != null)
        {
            for (var s = 0; s < min(1024,ds_list_size(track.model_part.shape_list)); s++)
            {
                if (weight_paint_shape(track,s) = null)
                    continue
                array_push(entries,[track,s])
                if (first || array_length(entries) >= 512)
                    return entries
            }
        }
    }
    return entries
}

function weight_paint_available(selected,reset)
{
    return array_length(weight_paint_candidates(selected,reset,true)) > 0
}

function action_weight_paint(reset = false)
{
    if (!is_cpp() || tl_edit_amount != 1 || window_busy != "" || window_state != "" || popup_current != null)
        return false
    var entries = weight_paint_candidates(tl_edit,reset);
    if (array_length(entries) = 0)
        return false
    action_tl_play_break()
    var labels = "[";
    for (var i = 0; i < array_length(entries); i++)
    {
        var entry = entries[i], track = entry[0], slot = entry[1];
        var shape = weight_paint_shape(track,slot);
        var label = track.display_name + " / Mesh " + string(slot+1);
        if (shape != null)
            label += " (" + string(array_length(shape.mesh_skin_weights)) + " corners)"
        else
            label += " (source unavailable)"
        if (slot < array_length(track.model_skin_override_invalid) && track.model_skin_override_invalid[slot])
            label += " — source changed"
        if (i > 0)
            labels += ","
        labels += cinematic_json_text(label)
    }
    labels += "]"
    var chosen = 0;
    if (reset || array_length(entries) > 1)
        chosen = motionforge_weight_pick(labels,reset)
    if (chosen < 0 || chosen >= array_length(entries))
        return false
    var entry = entries[chosen], track = entry[0], slot = entry[1];
    if (!instance_exists(track) || track.lock)
        return false
    if (track.model_mesh_motion_payload != "" && track.model_mesh_motion_slot = slot)
    {
        show_message("Remove the saved mesh simulation before changing skin weights; rebake afterwards.")
        return false
    }
    if (reset)
        return action_weight_paint_commit(track.save_id,slot,"")
    var shape = weight_paint_shape(track,slot);
    if (shape = null)
        return false
    var pose = [];
    if (slot < array_length(track.model_skin_pose))
        pose = track.model_skin_pose[slot]
    var result = motionforge_weight_workspace(shape.vbuffer_default,weight_paint_bone_names(shape),
        shape.mesh_skin_bind,shape.mesh_skin_weights,pose,weight_paint_find_override(track,slot),track.display_name);
    if (result = "")
        return false
    if (string_copy(result,1,6) = "ERROR:")
    {
        show_message(result)
        return false
    }
    if (result = "RESET")
        result = ""
    return action_weight_paint_commit(track.save_id,slot,result)
}

function action_weight_paint_commit(sid = "",slot = 0,payload = "")
{
    var track, entries;
    if (history_undo || history_redo)
    {
        track = save_id_find(history_data.weight_track_sid)
        entries = history_undo ? history_data.weight_before : history_data.weight_after
    }
    else
    {
        track = save_id_find(sid)
        if (!instance_exists(track) || track.object_index != obj_timeline || track.lock || slot < 0 || slot > 1023 ||
            (payload != "" && (!weight_paint_payload_valid(payload) || weight_paint_shape(track,slot) = null)))
            return false
        if (weight_paint_find_override(track,slot) = payload)
            return false
        entries = []
        var total = string_length(payload);
        for (var i = 0; i < array_length(track.model_skin_overrides); i++)
        {
            var record = track.model_skin_overrides[i];
            if (record[0] != slot)
            {
                array_push(entries,record)
                total += string_length(record[1])
            }
        }
        if (payload != "")
            array_push(entries,[slot,payload])
        if (total > 8000000 || array_length(entries) > 32)
        {
            show_message("The saved skin weight budget for this model part is exceeded. Reset an unused override first.")
            return false
        }
        var hist = history_set(action_weight_paint_commit);
        hist.weight_track_sid = sid
        hist.weight_before = track.model_skin_overrides
        hist.weight_after = entries
    }
    if (!instance_exists(track) || track.object_index != obj_timeline)
        return false
    with (track)
    {
        model_skin_overrides = entries
        model_skin_override_cache = []
        model_skin_override_invalid = []
        model_skin_pose = []
        tl_update_model_skin()
    }
    app_update_tl_edit()
    view_changed()
    return true
}


// A cache belongs to one concrete mesh instance. Source models and atlas/UV
// data remain immutable; the per-instance VBO is shared by every render pass.
function mesh_motion_is_live(payload)
{
    return is_string(payload) && string_copy(payload,1,5) = "MFL1:"
}
function mesh_motion_payload_valid(payload)
{
    if (!is_string(payload)) return false
    if (mesh_motion_is_live(payload))
        return string_length(payload) > 70 && string_length(payload) <= 4096
    return string_length(payload) > 16 && string_length(payload) <= 8000000 && string_copy(payload,1,5) = "MFM1:"
}

function mesh_motion_shape(track,slot)
{
    if (!instance_exists(track) || track.model_part = null || track.model_part.shape_list = null ||
        slot < 0 || slot >= ds_list_size(track.model_part.shape_list) || slot > 1023)
        return null
    var shape = track.model_part.shape_list[|slot];
    if (shape.type != "motionforge_mesh" || shape.vbuffer_default = null)
        return null
    return shape
}

function mesh_motion_candidates(selected,reset,first = false)
{
    var entries = [];
    if (!instance_exists(selected) || selected.lock) return entries
    var root = selected.part_of != null ? selected.part_of : selected;
    var count = root.part_list = null ? 0 : min(4096,ds_list_size(root.part_list));
    for (var t = -1; t < count; t++)
    {
        var track = t < 0 ? selected : root.part_list[|t];
        if (!instance_exists(track) || track.lock || (t >= 0 && track = selected)) continue
        if (reset)
        {
            if (track.model_mesh_motion_payload != "")
                array_push(entries,[track,track.model_mesh_motion_slot])
        }
        else if (track.model_part != null && track.model_part.shape_list != null)
        {
            for (var s = 0; s < min(1024,ds_list_size(track.model_part.shape_list)); s++)
            {
                if (mesh_motion_shape(track,s) = null) continue
                array_push(entries,[track,s])
                if (first || array_length(entries) >= 512) return entries
            }
        }
        if (array_length(entries) > 0 && (first || array_length(entries) >= 512)) return entries
    }
    return entries
}

function mesh_motion_available(selected,reset)
{
    return array_length(mesh_motion_candidates(selected,reset,true)) > 0
}

// Drop the evaluated cache buffer before returning to the original skin or
// default mesh. The resource-owned source buffer must never be destroyed.
function mesh_motion_release()
{
    if (is_cpp() && mesh_motion_is_live(model_mesh_motion_payload))
        motionforge_mesh_live_reset(id)
    if (!model_mesh_motion_active) return false
    var shape = mesh_motion_shape(id,model_mesh_motion_slot);
    if (shape != null && model_shape_vbuffer_map != null)
    {
        var old = model_shape_vbuffer_map[?shape];
        if (!is_undefined(old) && old = model_mesh_motion_buffer && old != shape.vbuffer_default)
        {
            vbuffer_destroy(old)
            model_shape_vbuffer_map[?shape] = shape.vbuffer_default
        }
        if (model_mesh_motion_slot < array_length(model_skin_pose))
            model_skin_pose[model_mesh_motion_slot] = []
    }
    model_mesh_motion_active = false
    model_mesh_motion_buffer = null
    model_mesh_motion_last = -1
    model_part_shape_data_update = true
    tl_update_model_shape_render(true)
    return true
}

// Use explicit collider IDs in stable timeline order, so changing membership
// resets history instead of sweeping one physical obstacle into another.
function mesh_live_colliders(track)
{
    var bounds = "[", keys = "[", n = 0;
    for (var t = 0; t < ds_list_size(app.project_timeline_list); t++)
    {
        var collider = app.project_timeline_list[|t];
        if (collider = track || collider.physics_settings[0] != 2 || !physics_timeline_eligible(collider)) continue
        var box = null;
        with (collider) box = tl_get_bounds(true)
        if (box = null || box[1][X] <= box[0][X] || box[1][Y] <= box[0][Y] || box[1][Z] <= box[0][Z]) continue
        if (n >= 64) return []
        if (n > 0) { bounds += ","; keys += ","; }
        bounds += "["+physics_json_vec(box[0])+","+physics_json_vec(box[1])+"]"
        keys += cinematic_json_text(collider.save_id)
        n++
    }
    return [bounds+"]",keys+"]"]
}

// Run only after native FK/IK and skinning. The existing per-instance buffer
// contains the underlying posed skin before this function deforms it.
function mesh_live_fallback(shape)
{
    motionforge_mesh_live_reset(id)
    if (shape != null && array_length(shape.mesh_skin_bones) > 0 && model_shape_vbuffer_map != null &&
        model_mesh_motion_slot < array_length(model_skin_pose) &&
        array_length(model_skin_pose[model_mesh_motion_slot]) = array_length(shape.mesh_skin_bones))
    {
        // The final skin pass has already restored this buffer. Keep the
        // current authored pose instead of reverting to bind-pose geometry.
        model_mesh_motion_active = false
        model_mesh_motion_buffer = null
        model_mesh_motion_last = -1
        model_skin_pose[model_mesh_motion_slot] = []
        return true
    }
    return mesh_motion_release()
}

function tl_update_mesh_live()
{
    var shape = mesh_motion_shape(id,model_mesh_motion_slot);
    if (shape = null) { model_mesh_motion_status = "Source mesh is unavailable"; return mesh_live_fallback(shape); }
    if (model_mesh_motion_source != shape.vbuffer_default)
    {
        motionforge_mesh_live_reset(id)
        var collision = motionforge_mesh_live_collision(shape.vbuffer_default,model_mesh_motion_payload,app.project_tempo,block_size);
        model_mesh_motion_cache = [collision]
        model_mesh_motion_source = shape.vbuffer_default
        model_mesh_motion_invalid = collision < 0
        if (model_mesh_motion_invalid) model_mesh_motion_status = motionforge_mesh_live_error()
    }
    if (model_mesh_motion_invalid) return mesh_live_fallback(shape)
    var proxies = ["[]","[]"];
    if (model_mesh_motion_cache[0] = 1)
        proxies = mesh_live_colliders(id)
    if (array_length(proxies) != 2)
    {
        model_mesh_motion_status = "Too many collision proxies"
        return mesh_live_fallback(shape)
    }
    if (model_shape_vbuffer_map = null) model_shape_vbuffer_map = ds_int_map_create()
    var buf = model_shape_vbuffer_map[?shape];
    if (is_undefined(buf) || buf = null || buf = shape.vbuffer_default) buf = -1
    var posed = shape.vbuffer_default;
    if (array_length(shape.mesh_skin_bones) > 0)
    {
        // Missing/invalid skin bindings must not be passed as an animated pose.
        if (buf < 0 || model_mesh_motion_slot >= array_length(model_skin_pose) ||
            array_length(model_skin_pose[model_mesh_motion_slot]) != array_length(shape.mesh_skin_bones))
        {
            model_mesh_motion_status = "Unresolved source skin"
            return mesh_live_fallback(shape)
        }
        posed = buf
    }
    var meshworld = matrix_multiply(shape.matrix,matrix_render);
    var result = motionforge_mesh_live_step(id,buf,shape.vbuffer_default,posed,model_mesh_motion_payload,meshworld,
        proxies[0],proxies[1],app.timeline_marker,app.project_tempo,block_size);
    if (result < 0)
    {
        model_mesh_motion_status = motionforge_mesh_live_error()
        // If the native solver rejected a pose, the skin was already restored
        // by the preceding pass; clear the transient state and try next frame.
        return mesh_live_fallback(shape)
    }
    model_shape_vbuffer_map[?shape] = result
    model_mesh_motion_active = true
    model_mesh_motion_status = "Live preview active"
    model_mesh_motion_buffer = result
    model_mesh_motion_last = app.timeline_marker
    model_part_shape_data_update = true
    tl_update_model_shape_render(true)
    return true
}

function tl_update_mesh_motion()
{
    if (!is_cpp() || model_mesh_motion_payload = "") return mesh_motion_release()
    var shape = mesh_motion_shape(id,model_mesh_motion_slot);
    if (shape = null) return mesh_motion_release()
    if (model_mesh_motion_source != shape.vbuffer_default)
    {
        mesh_motion_release()
        // Decode/validate only on source or cache change; invalid caches fall
        // back to the unmodified imported mesh rather than partially applying.
        model_mesh_motion_cache = motionforge_mesh_motion_decode(shape.vbuffer_default,model_mesh_motion_payload)
        model_mesh_motion_source = shape.vbuffer_default
        model_mesh_motion_invalid = array_length(model_mesh_motion_cache) != 5
    }
    if (model_mesh_motion_invalid) return mesh_motion_release()
    var cache = model_mesh_motion_cache;
    var localframe = app.timeline_marker-cache[0];
    if (localframe < 0 || localframe > cache[1]-1) return mesh_motion_release()
    if (model_mesh_motion_active && model_mesh_motion_last = localframe) return false
    if (model_shape_vbuffer_map = null) model_shape_vbuffer_map = ds_int_map_create()
    var buffer = model_shape_vbuffer_map[?shape];
    if (is_undefined(buffer) || buffer = null || buffer = shape.vbuffer_default) buffer = -1
    var first = floor(localframe), next = min(cache[1]-1,first+1);
    var result = motionforge_mesh_motion_apply(buffer,shape.vbuffer_default,cache[3],cache[4][first],cache[4][next],localframe-first);
    if (result < 0)
    {
        model_mesh_motion_invalid = true
        return mesh_motion_release()
    }
    model_shape_vbuffer_map[?shape] = result
    model_mesh_motion_active = true
    model_mesh_motion_buffer = result
    model_mesh_motion_last = localframe
    model_part_shape_data_update = true
    tl_update_model_shape_render(true)
    return true
}

function action_mesh_motion_commit(sid = "",slot = -1,payload = "")
{
    var track, data;
    if (history_undo || history_redo)
    {
        track = save_id_find(history_data.mesh_motion_sid)
        data = history_undo ? history_data.mesh_motion_before : history_data.mesh_motion_after
    }
    else
    {
        track = save_id_find(sid)
        if (!instance_exists(track) || track.lock || (payload != "" && (!mesh_motion_payload_valid(payload) || mesh_motion_shape(track,slot) = null)))
            return false
        if (track.model_mesh_motion_slot = slot && track.model_mesh_motion_payload = payload) return false
        var hist = history_set(action_mesh_motion_commit);
        hist.mesh_motion_sid = sid
        hist.mesh_motion_before = [track.model_mesh_motion_slot,track.model_mesh_motion_payload]
        hist.mesh_motion_after = [slot,payload]
        data = hist.mesh_motion_after
    }
    if (!instance_exists(track)) return false
    with (track)
    {
        mesh_motion_release()
        model_mesh_motion_slot = data[0]
        model_mesh_motion_payload = data[1]
        model_mesh_motion_source = null
        model_mesh_motion_cache = []
        model_mesh_motion_invalid = false
        model_mesh_motion_status = ""
        model_skin_pose = []
        update_matrix = true
    }
    physics_bake_refresh(timeline_marker)
    return true
}

function action_mesh_motion(reset = false)
{
    if (!is_cpp() || tl_edit_amount != 1 || window_busy != "" || window_state != "" || popup_current != null)
        return false
    var entries = mesh_motion_candidates(tl_edit,reset);
    if (array_length(entries) = 0) return false
    var labels = "[";
    for (var i = 0; i < array_length(entries); i++)
    {
        if (i > 0) labels += ","
        labels += cinematic_json_text(entries[i][0].display_name+" / Mesh "+string(entries[i][1]+1))
    }
    labels += "]"
    var chosen = array_length(entries) = 1 ? 0 : motionforge_mesh_motion_pick(labels,reset);
    if (chosen < 0 || chosen >= array_length(entries)) return false
    var track = entries[chosen][0], slot = entries[chosen][1];
    if (!instance_exists(track) || track.lock) return false
    if (reset) return action_mesh_motion_commit(track.save_id,-1,"")
    var shape = mesh_motion_shape(track,slot);
    if (shape = null) return false
    action_tl_play_break()
    var config = motionforge_mesh_motion_setup(shape.vbuffer_default,track.display_name,env_ground_show,mesh_motion_is_live(track.model_mesh_motion_payload) ? track.model_mesh_motion_payload : "");
    if (config = "") return false
    if (string_copy(config,1,6) = "ERROR:") { show_message(config); return false; }
    var options = json_load_from_string(config,null);
    if (!ds_map_valid(options)) return false
    var frames = value_get_real(options[?"frames"],0), collision = value_get_real(options[?"collision"],false);
    var live = value_get_real(options[?"live"],false);
    ds_map_destroy(options)
    if (live)
    {
        var setting = motionforge_mesh_live_prepare(shape.vbuffer_default,config,project_tempo,block_size);
        if (!mesh_motion_payload_valid(setting)) { show_message(setting); return false; }
        if (!action_mesh_motion_commit(track.save_id,slot,setting)) return false
        toast_new(e_toast.INFO,"Live mesh enabled. Play the timeline to simulate; bake a cache before movie export.")
        return true
    }
    if (frames < 1 || frames > 240 || floor(frames) != frames) return false
    var marker = timeline_marker, start = max(0,round(marker));
    if (start > 10000000) return false
    var original = track.model_mesh_motion_payload, originalslot = track.model_mesh_motion_slot;
    // During sampling restore the underlying native skin, not a previous
    // simulation's vertices. No project values or keyframes are overwritten.
    with (track)
    {
        mesh_motion_release()
        model_mesh_motion_payload = ""
        model_mesh_motion_source = null
        model_mesh_motion_cache = []
        model_skin_pose = []
    }
    physics_bake_refresh(start)
    var boxes = collision ? secondary_motion_static_boxes([track]) : "[]";
    var colliders = collision ? secondary_motion_moving_colliders([track]) : [];
    var failed = boxes = "" || array_length(colliders)*(frames+1) > 4096 ? "Collider sample budget exceeded." : "";
    var samples = [], matrices = [], moving = "[", count = 0, source = shape.vbuffer_default;
    for (var f = 0; f <= frames && failed = ""; f++)
    {
        physics_bake_refresh(start+f)
        if (!instance_exists(track) || mesh_motion_shape(track,slot) != shape || shape.vbuffer_default != source)
        {
            failed = "Source geometry changed during the bake."
            break
        }
        var posebuffer = source;
        if (track.model_shape_vbuffer_map != null)
        {
            var current = track.model_shape_vbuffer_map[?shape];
            if (!is_undefined(current) && current != null) posebuffer = current
        }
        if (array_length(shape.mesh_skin_bones) > 0 && posebuffer = source)
        {
            failed = "The source skin could not be evaluated. Resolve its joints before simulating."
            break
        }
        var meshmatrix = matrix_multiply(shape.matrix,track.matrix_render);
        var sample = motionforge_mesh_motion_sample(source,posebuffer,meshmatrix);
        if (f = 0) count = array_length(sample)
        if (count < 9 || count mod 3 != 0 || array_length(sample) != count || count/3*(frames+1) > 200000)
        {
            failed = "Invalid mesh pose, divergent skin seam or vertex/frame sample budget exceeded."
            break
        }
        array_push(samples,sample)
        array_push(matrices,matrix_copy(meshmatrix))
        if (array_length(colliders) > 0)
        {
            var bounds = secondary_motion_moving_bounds(colliders);
            if (bounds = "") { failed = "Invalid animated collision bounds."; break; }
            if (f > 0) moving += ","
            moving += bounds
        }
    }
    moving += "]"
    var result = "";
    if (failed = "")
    {
        var request = "{\"config\":"+config+",\"boxes\":"+boxes+
            (array_length(colliders)>0 ? ",\"movingBoxes\":"+moving : "")+"}";
        result = motionforge_mesh_motion_bake(source,request,samples,matrices,start,project_tempo,block_size)
    }
    // Restore previous scene state on both success and failure; commit through
    // a separate undo record only if every sample has validated.
    with (track)
    {
        model_mesh_motion_payload = original
        model_mesh_motion_slot = originalslot
        model_mesh_motion_source = null
        model_mesh_motion_cache = []
        model_mesh_motion_invalid = false
        model_skin_pose = []
    }
    physics_bake_refresh(marker)
    if (failed != "") { show_message(failed); return false; }
    if (!mesh_motion_payload_valid(result)) { show_message(result = "" ? "Mesh simulation failed." : result); return false; }
    if (!action_mesh_motion_commit(track.save_id,slot,result)) return false
    toast_new(e_toast.INFO,"Mesh deformation baked into the selected mesh instance. Undo is available.")
    return true
}

// Secondary Motion works on existing, individually editable root tracks,
// in timeline order. It does not make unbound particles or dummy meshes.
function secondary_motion_targets()
{
    var tracks = [];
    for (var t = 0; t < ds_list_size(project_timeline_list); t++)
    {
        var track = project_timeline_list[|t];
        if (track.selected)
        {
            if (track.lock || !physics_timeline_eligible(track))
                return []
            array_push(tracks,track)
            if (array_length(tracks) > 128)
                return []
        }
    }
    return tracks
}

function secondary_motion_position(track)
{
    var position = [];
    with (track)
    {
        keyframe_value_cache_valid = false
        tl_update_values()
        if (physics_values_compatible())
            position = [value[e_value.POS_X],value[e_value.POS_Y],value[e_value.POS_Z]]
    }
    return position
}

function secondary_motion_vector_text(position)
{
    return "[" + string_format(position[0],0,9) + "," + string_format(position[1],0,9) + "," + string_format(position[2],0,9) + "]"
}

function secondary_motion_static_boxes(tracks)
{
    var boxes = "[", count = 0;
    for (var t = 0; t < ds_list_size(project_timeline_list); t++)
    {
        var track = project_timeline_list[|t];
        if (track.physics_settings[0] != 2 || !physics_timeline_eligible(track) || track.animated || array_contains(tracks,track))
            continue
        var bounds = null;
        with (track)
            bounds = tl_get_bounds(true)
        if (bounds = null)
            continue
        var lo = bounds[0], hi = bounds[1];
        if (hi[X] <= lo[X] || hi[Y] <= lo[Y] || hi[Z] <= lo[Z])
            continue
        if (count >= 64)
            return ""
        if (count > 0)
            boxes += ","
        boxes += "[" + physics_json_vec(lo) + "," + physics_json_vec(hi) + "]"
        count++
    }
    return boxes + "]"
}

// Collect explicit animated collider tracks once. The ID list is fixed for
// the full bake, so frames cannot silently swap or drop moving obstacles.
function secondary_motion_moving_colliders(tracks)
{
    var result = [];
    for (var t = 0; t < ds_list_size(project_timeline_list); t++)
    {
        var track = project_timeline_list[|t];
        if (track.physics_settings[0] = 2 && physics_timeline_eligible(track) && track.animated && !array_contains(tracks,track))
            array_push(result,track)
    }
    return result
}
function secondary_motion_moving_bounds(colliders)
{
    var text = "[";
    for (var i = 0; i < array_length(colliders); i++)
    {
        var track = colliders[i], bounds = null;
        if (!instance_exists(track)) return ""
        with (track) bounds = tl_get_bounds(true)
        if (bounds = null) return ""
        var lo = bounds[0], hi = bounds[1];
        if (hi[X] <= lo[X] || hi[Y] <= lo[Y] || hi[Z] <= lo[Z]) return ""
        if (i > 0) text += ","
        text += "["+physics_json_vec(lo)+","+physics_json_vec(hi)+"]"
    }
    return text+"]"
}

function action_secondary_motion()
{
    if (!is_cpp() || window_state != "" || window_busy != "" || popup_current != null)
        return false
    var tracks = secondary_motion_targets(), count = array_length(tracks);
    if (count < 2)
    {
        show_message("Select 2–128 unlocked root scene objects. The timeline order defines the particle links.")
        return false
    }
    var names = "[";
    for (var t = 0; t < count; t++)
    {
        if (t > 0)
            names += ","
        names += cinematic_json_text(tracks[t].display_name)
    }
    names += "]"
    action_tl_play_break()
    var config = motionforge_secondary_setup(names,env_ground_show);
    if (config = "")
        return false
    var map = json_load_from_string(config,null);
    if (!ds_map_valid(map))
        return false
    var frames = value_get_real(map[?"frames"],0), mode = value_get_string(map[?"mode"],"");
    var fixed = mode = "cloth" || mode = "hair" ? value_get_real(map[?"columns"],0) : 1;
    var collision = value_get_real(map[?"collision"],false);
    ds_map_destroy(map)
    if (frames < 1 || frames > 900 || floor(frames) != frames || count*(frames+1) > 4096 ||
        fixed < 1 || fixed >= count || floor(fixed) != fixed || ((mode = "cloth" || mode = "hair") && count mod fixed != 0))
        return false
    var marker = timeline_marker, start = max(0,round(marker));
    physics_bake_refresh(start)
    var initial = "[", failed = "";
    for (var t = 0; t < count; t++)
    {
        var position = secondary_motion_position(tracks[t]);
        if (array_length(position) != 3)
        {
            failed = "A selected track uses a path, position target or incompatible positional modifier."
            break
        }
        if (t > 0)
            initial += ","
        initial += secondary_motion_vector_text(position)
    }
    initial += "]"
    var boxes = collision ? secondary_motion_static_boxes(tracks) : "[]";
    if (boxes = "")
        failed = "Too many static physics colliders; select fewer than 65 enabled static bounds."
    var colliders = collision ? secondary_motion_moving_colliders(tracks) : [];
    if (array_length(colliders) > 64 || array_length(colliders)*(frames+1) > 4096)
        failed = "Animated collider sample budget exceeded; reduce bake duration or collider count."
    var anchors = "[", moving = "[";
    for (var f = 0; f <= frames && failed = ""; f++)
    {
        if (f > 0)
            anchors += ","
        anchors += "["
        timeline_marker = start+f
        if (array_length(colliders) > 0)
        {
            physics_bake_refresh(start+f)
            var bounds = secondary_motion_moving_bounds(colliders);
            if (bounds = "") { failed = "An animated collider has invalid bounds."; break; }
            if (f > 0) moving += ","
            moving += bounds
        }
        for (var a = 0; a < fixed; a++)
        {
            var anchor = secondary_motion_position(tracks[a]);
            if (array_length(anchor) != 3)
            {
                failed = "A pinned track has an incompatible animated position driver."
                break
            }
            if (a > 0)
                anchors += ","
            anchors += secondary_motion_vector_text(anchor)
        }
        anchors += "]"
    }
    anchors += "]"
    moving += "]"
    if (failed != "")
    {
        physics_bake_refresh(marker)
        show_message(failed)
        return false
    }
    var request = "{\"config\":" + config + ",\"fps\":" + string_format(project_tempo,0,9) +
        ",\"units\":" + string_format(block_size,0,9) + ",\"positions\":" + initial +
        ",\"anchors\":" + anchors + ",\"boxes\":" + boxes +
        (array_length(colliders)>0 ? ",\"movingBoxes\":" + moving : "") + "}";
    var decoded = json_load_from_string(motionforge_secondary_bake(request),null);
    if (!ds_map_valid(decoded))
    {
        physics_bake_refresh(marker)
        show_message("Secondary motion returned an invalid result.")
        return false
    }
    if (!value_get_real(decoded[?"ok"],false))
        failed = value_get_string(decoded[?"error"],"Secondary motion failed.")
    var baked = decoded[?"tracks"], pending = [];
    if (failed = "" && (!ds_list_valid(baked) || ds_list_size(baked) != count-fixed || value_get_real(decoded[?"fixed"],0) != fixed))
        failed = "Secondary motion returned a mismatched track list."
    for (var t = fixed; t < count && failed = ""; t++)
    {
        var positions = baked[|t-fixed], track = tracks[t];
        if (!instance_exists(track) || track.lock || !ds_list_valid(positions) || ds_list_size(positions) != frames+1)
        {
            failed = "A baked track is unavailable or has invalid samples."
            break
        }
        for (var f = 0; f <= frames; f++)
        {
            var sample = positions[|f];
            if (!ds_list_valid(sample) || ds_list_size(sample) != 3)
                failed = "A simulation sample is malformed."
            else for (var axis = 0; axis < 3; axis++)
                if (!is_real(sample[|axis]) || !(abs(sample[|axis]) <= 16000000))
                    failed = "A simulation sample exceeds the safe scene extent."
        }
        if (failed != "")
            break
        with (track)
        {
            app.timeline_marker = start
            keyframe_value_cache_valid = false
            tl_update_values()
            var before = physics_keyframes_capture();
            var after = physics_keyframes_bake(before,positions,point3D(0),start,frames);
            if (after = null)
                failed = "An animated position driver would override the baked movement."
            else
                array_push(pending,[save_id,before,after])
        }
    }
    ds_map_destroy(decoded)
    physics_bake_refresh(marker)
    if (failed != "")
    {
        show_message(failed)
        return false
    }
    // Share the real physics history handler. Nothing is changed until every
    // generated position, affected keyframe and stable ID has been validated.
    var hobj = history_set(action_tl_physics_bake);
    hobj.physics_bake_ids = []
    hobj.physics_bake_before = []
    hobj.physics_bake_after = []
    for (var p = 0; p < array_length(pending); p++)
    {
        var edit = pending[p];
        array_push(hobj.physics_bake_ids,edit[0])
        array_push(hobj.physics_bake_before,edit[1])
        array_push(hobj.physics_bake_after,edit[2])
        with (save_id_find(edit[0]))
            physics_keyframes_apply(edit[2])
    }
    physics_bake_refresh(marker)
    toast_new(e_toast.INFO,"Secondary motion baked: " + string(array_length(pending)) + " tracks; Undo restores original keys.")
    return true
}
