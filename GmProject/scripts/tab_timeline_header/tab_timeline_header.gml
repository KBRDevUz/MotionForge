/// @arg headerx
/// @arg headery
/// @arg headerwidth
/// @arg headerheight
/// @arg layout

function tab_timeline_header(headerx, headery, headerw, headerh, layout)
{
	var timex, timelabel, maxpos, hrs;
	var columns = layout[1], timecells = layout[2], timewid = timecells * 28;
	var capacity = layout[3], pages = layout[4];
	timeline_header_page = clamp(timeline_header_page, 0, pages - 1)
	var page = timeline_header_page;
	if (headerw < 64 || content_height < 32) return 0;
	draw_box(headerx, headery, headerw, min(headerh, content_height), false, c_level_top, 1)
	for (var row = 1; row < layout[0] / 32 && row * 32 < content_height; row++)
		draw_box(headerx + 8, headery + row * 32, max(0, headerw - 16), 1, false, c_border, a_border * .55)
	timex = headerx + 8
	content_mouseon = app_mouse_box(headerx, headery, headerw, min(headerh, content_height), "place") && !popup_mouseon && !toast_mouseon && !context_menu_mouseon

	if (pages > 1)
	{
		var navx = headerx + 4 + columns * 28;
		tip_set(string(page + 1) + " / " + string(pages), navx, headery + 4, layout[5] * 28 - 4, 24)
		if (layout[5] == 2)
		{
			if (draw_button_icon("timeline/header/pageprev", navx, headery + 4, 24, 24, false, icons.CHEVRON_LEFT_TINY, null, page <= 0))
				timeline_header_page = max(0, page - 1)
			navx += 28
		}
		if (draw_button_icon("timeline/header/pagenext", navx, headery + 4, 24, 24, false, icons.CHEVRON_RIGHT_TINY, null, layout[5] == 2 && page >= pages - 1))
			timeline_header_page = (page + 1) mod pages
		// Keep the old page until the next draw so one click cannot trigger a new-page action.
	}
	var firstslot = page * capacity;
	var lastslot = firstslot + capacity;
	if (page == 0 && timewid >= 28)
	{
		clip_begin(headerx, headery, timewid - 4, 32)

		// Current time
		draw_set_font(font_heading)
		timelabel = timeline_show_frames ? text_get("timeline/frame", floor(timeline_marker)) : string_time_seconds(timeline_marker / project_tempo, false)
		draw_label(timelabel, timex, headery + 32 - 6, fa_left, fa_bottom, c_text_main, a_text_main)

		// Advance X
		maxpos = max(timeline_length, timeline_marker)
		hrs = floor((maxpos / project_tempo) / 3600)
		if (timeline_show_frames)
			timex += string_width(text_get("timeline/frame", string_repeat("0", string_length(string(floor(maxpos))))))
		else if (hrs > 0)
			timex += string_width(string(hrs) + ":00:00.000")
		else
			timex += string_width("00:00.000")

		// Time length
		draw_set_font(font_subheading)
		timelabel = timeline_show_frames ? " / " + string(timeline_length) : " / " + string_time_seconds(timeline_length / project_tempo, false)
		draw_label(timelabel, timex, headery + 32 - 7, fa_left, fa_bottom, c_text_secondary, a_text_secondary)
		timex += string_width(timelabel)

		// Time selected
		if (timeline_region_start != null && (timeline_region_start != timeline_region_end))
		{
			timelabel = " (" + (timeline_show_frames ? string(timeline_region_end - timeline_region_start) : string_time_seconds((timeline_region_end - timeline_region_start) / project_tempo, false)) + ")"
			draw_label(timelabel, timex, headery + 32 - 7, fa_left, fa_bottom, c_accent, a_accent)
			timex += string_width(timelabel)
		}

		timex += 8
		clip_end()

		// Right click timeline timer
		context_menu_area(headerx, headery, timewid, 32, "toolbar/view/timeline/playback", null, null, null, null)
	}

	var slot = timecells;
	var position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw);
	var buttonsx = position[0];
	var buttonsy = position[1];

	// Previous keyframe
	draw_button_icon("timeline/previouskeyframe", buttonsx, buttonsy, 24, 24, false, icons.KEYFRAME_PREVIOUS, action_tl_keyframe_previous, timeline_playing, "tooltip/tl/previous_keyframe")
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Previous frame
	tip_set_keybind(e_keybind.FRAME_PREVIOUS)
	draw_button_icon("timeline/previousframe", buttonsx, buttonsy, 24, 24, false, icons.FRAME_PREVIOUS, action_tl_frame_previous, timeline_playing, "tooltip/tl/previous_frame")
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Stop
	draw_button_icon("timeline/stop", buttonsx, buttonsy, 24, 24, false, icons.STOP, action_tl_play_stop, false, "tooltip/tl/stop")
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Play
	tip_set_keybind(e_keybind.PLAY)
	if (draw_button_icon("timeline/play", buttonsx, buttonsy, 24, 24, timeline_playing, timeline_playing ? icons.PAUSE : icons.PLAY, null, false, timeline_playing ? "tooltip/tl/pause" : "tooltip/tl/play"))
		action_tl_play()
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Skip to region start and play
	if (draw_button_icon("timeline/playregion", buttonsx, buttonsy, 24, 24, false, icons.PLAY_REGION, null, timeline_region_start = null, "tooltip/tl/play_region"))
	{
		timeline_marker = timeline_region_start

		if (timeline_playing)
			action_tl_play()

		action_tl_play()
	}

	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Next frame
	tip_set_keybind(e_keybind.FRAME_NEXT)
	draw_button_icon("timeline/nextframe", buttonsx, buttonsy, 24, 24, false, icons.FRAME_NEXT, action_tl_frame_next, timeline_playing, "tooltip/tl/next_frame")
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Next keyframe
	draw_button_icon("timeline/nextkeyframe", buttonsx, buttonsy, 24, 24, false, icons.KEYFRAME_NEXT, action_tl_keyframe_next, timeline_playing, "tooltip/tl/next_keyframe")
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]

	// Loop
	var simpleseam = (!setting_advanced_mode && timeline_seamless_repeat);
	tooltip = timeline_repeat || simpleseam ? "tooltip/tl/disable_loop" : "tooltip/tl/enable_loop"
	if (draw_button_icon("timeline/loop", buttonsx, buttonsy, 24, 24, timeline_repeat || simpleseam, simpleseam ? icons.REPEAT_SEAMLESS : icons.REPEAT, null, false, tooltip))
		action_tl_play_repeat()

	if (setting_advanced_mode)
	{
		slot += 1
		position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
		buttonsx = position[0]
		buttonsy = position[1]
		tooltip = timeline_seamless_repeat ? "tooltip/tl/disable_seamless_loop" : "tooltip/tl/enable_seamless_loop"
		if (draw_button_icon("timeline/seamlessloop", buttonsx, buttonsy, 24, 24, timeline_seamless_repeat, icons.REPEAT_SEAMLESS, null, false, tooltip))
			action_tl_play_repeat(true)
	}

	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Zoom out
	if (draw_button_icon("timeline/zoomout", buttonsx, buttonsy, 24, 24, false, icons.ZOOM_OUT, null, timeline_zoom_goal <= 0.25, "tooltip/tl/zoom_out"))
		timeline_zoom_button = 1
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Zoom in
	if (draw_button_icon("timeline/zoomin", buttonsx, buttonsy, 24, 24, false, icons.ZOOM_IN, null, timeline_zoom_goal >= 32, "tooltip/tl/zoom_in"))
		timeline_zoom_button = -1

	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Interval settings
	draw_button_icon("timeline/intervals", buttonsx, buttonsy, 24, 24, timeline_intervals_show, icons.STOPWATCH, action_tl_intervals_show, false, timeline_intervals_show ? "tooltip/tl/intervals_hide" : "tooltip/tl/intervals_show")
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	if (draw_button_icon("timeline/intervalsettings", buttonsx, buttonsy, 16, 24, settings_menu_name = "timeline/intervalsettings", icons.CHEVRON_DOWN_TINY, null, false))
	{
		menu_settings_set(buttonsx, buttonsy, "timeline/intervalsettings", 24)
		settings_menu_script = tl_interval_settings_draw
	}

	if (slot >= firstslot && slot < lastslot && settings_menu_name = "timeline/intervalsettings" && settings_menu_ani_type != "hide")
		current_microani.active.value = true

	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Record keyframes
	tooltip = timeline_record_keyframes ? "tooltip/tl/record_keyframes_disable" : "tooltip/tl/record_keyframes_enable"
	draw_button_icon("timeline/recordkeyframes", buttonsx, buttonsy, 24, 24, timeline_record_keyframes, icons.RECORDKEY, action_tl_record_keyframes, false, tooltip)
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	if (draw_button_icon("timeline/recordkeyframessettings", buttonsx, buttonsy, 16, 24, settings_menu_name = "timeline/recordkeyframessettings", icons.CHEVRON_DOWN_TINY, null, false))
	{
		menu_settings_set(buttonsx, buttonsy, "timeline/recordkeyframessettings", 24)
		settings_menu_script = tl_record_keyframes_settings_draw
	}

	if (slot >= firstslot && slot < lastslot && settings_menu_name = "timeline/recordkeyframessettings" && settings_menu_ani_type != "hide")
		current_microani.active.value = true

	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Pop out/back button
	if (window_get_current() = e_window.MAIN)
	{
		if (draw_button_icon("tab/popout", buttonsx, buttonsy, 24, 24, false, icons.EXTERNAL, null, false, "tooltip/tl/pop_out"))
		{
			panel_tab_list_remove(tab.panel, tab)
			window_create(tab.window, content_x, content_y, content_width, content_height)
		}
	}
	else
	{
		if (draw_button_icon("tab/popback", buttonsx, buttonsy, 24, 24, false, icons.INTERNAL, null, false, "tooltip/tl/pop_in"))
			window_close(tab.window)
	}
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]

	// Keyframe actions
	tip_set_keybind(e_keybind.KEYFRAMES_CREATE)
	if (draw_button_icon("timeline/keyframescreate", buttonsx, buttonsy, 24, 24, false, icons.KEYFRAME, null, tl_edit_amount = 0, "context_menu/tl/keyframes/create"))
		action_tl_keyframes_create()
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	tip_set_keybind(e_keybind.KEYFRAMES_CUT)
	if (draw_button_icon("timeline/keyframescut", buttonsx, buttonsy, 24, 24, false, icons.CUT_KEYFRAME, null, !timeline_settings_keyframes, "context_menu/tl/keyframes/cut"))
		action_tl_keyframes_cut()
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	tip_set_keybind(e_keybind.KEYFRAMES_COPY)
	if (draw_button_icon("timeline/keyframescopy", buttonsx, buttonsy, 24, 24, false, icons.COPY_KEYFRAME, null, !timeline_settings_keyframes, "context_menu/tl/keyframes/copy"))
		tl_keyframes_copy()
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	tip_set_keybind(e_keybind.KEYFRAMES_PASTE)
	if (draw_button_icon("timeline/keyframespaste", buttonsx, buttonsy, 24, 24, false, icons.PASTE_KEYFRAME, null, copy_kf_amount = 0, "context_menu/tl/keyframes/paste"))
		action_tl_keyframes_paste(timeline_marker)
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	tip_set_keybind(e_keybind.KEYFRAMES_DELETE)
	if (draw_button_icon("timeline/keyframesdelete", buttonsx, buttonsy, 24, 24, false, icons.DELETE_KEYFRAME, null, !timeline_settings_keyframes, "context_menu/tl/keyframes/delete"))
		action_tl_keyframes_remove()
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]

	// Transition shortcuts
	var transitiondisabled, curtransition, buttonmouseon;
	transitiondisabled = !timeline_settings_keyframes && (tl_edit = null || !tl_edit.animated)
	curtransition = (tl_edit != null ? tl_edit.value[e_value.TRANSITION] : "linear")

	// Linear
	if (draw_button_icon("timeline/transitionlinear", buttonsx, buttonsy, 24, 24, curtransition = "linear", icons.EASE_LINEAR, null, transitiondisabled, "tooltip/tl/transition/linear"))
		action_tl_frame_transition("linear")
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Ease in
	buttonmouseon = content_mouseon && app_mouse_box(buttonsx, buttonsy, 24, 24) && !transitiondisabled
	if (draw_button_icon("timeline/transitioneasein", buttonsx, buttonsy, 24, 24, string_contains(curtransition, "easein") && !string_contains(curtransition, "easeinout"), icons.EASE_IN, null, transitiondisabled, "tooltip/tl/transition/ease_in"))
		action_tl_frame_transition(timeline.transition_easein)

	if (buttonmouseon && mouse_right_released)
	{
		menu_settings_set(buttonsx, buttonsy + 24, "timeline/transitionquickeasein", 0)
		settings_menu_menu = "easein"
		settings_menu_script = menu_settings_transitions
		settings_menu_w = min(244, max(24, window_width - 16))
		settings_menu_x = clamp(settings_menu_x, 8, max(8, window_width - settings_menu_w - 8))
		settings_menu_h = 150
		settings_menu_quick = true

		if (settings_menu_y + settings_menu_h + 32 > window_height)
			settings_menu_y = (window_height - (settings_menu_h + 32))
	}
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Ease out
	buttonmouseon = content_mouseon && app_mouse_box(buttonsx, buttonsy, 24, 24) && !transitiondisabled
	if (draw_button_icon("timeline/transitioneaseout", buttonsx, buttonsy, 24, 24, string_contains(curtransition, "easeout") && !string_contains(curtransition, "easeinout"), icons.EASE_OUT, null, transitiondisabled, "tooltip/tl/transition/ease_out"))
		action_tl_frame_transition(timeline.transition_easeout)

	if (buttonmouseon && mouse_right_released)
	{
		menu_settings_set(buttonsx, buttonsy + 24, "timeline/transitionquickeaseout", 0)
		settings_menu_menu = "easeout"
		settings_menu_script = menu_settings_transitions
		settings_menu_w = min(244, max(24, window_width - 16))
		settings_menu_x = clamp(settings_menu_x, 8, max(8, window_width - settings_menu_w - 8))
		settings_menu_h = 150
		settings_menu_quick = true

		if (settings_menu_y + settings_menu_h + 32 > window_height)
			settings_menu_y = (window_height - (settings_menu_h + 32))
	}
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Ease in/out
	buttonmouseon = content_mouseon && app_mouse_box(buttonsx, buttonsy, 24, 24) && !transitiondisabled
	if (draw_button_icon("timeline/transitioneaseinout", buttonsx, buttonsy, 24, 24, string_contains(curtransition, "easeinout") || string_contains(curtransition, "bezier"), icons.EASE_IN_OUT, null, transitiondisabled, "tooltip/tl/transition/ease_in_out"))
		action_tl_frame_transition(timeline.transition_easeinout)

	if (buttonmouseon && mouse_right_released)
	{
		menu_settings_set(buttonsx, buttonsy + 24, "timeline/transitionquickeaseinout", 0)
		settings_menu_menu = "easeinout"
		settings_menu_script = menu_settings_transitions
		settings_menu_w = min(244, max(24, window_width - 16))
		settings_menu_x = clamp(settings_menu_x, 8, max(8, window_width - settings_menu_w - 8))
		settings_menu_h = 150
		settings_menu_quick = true

		if (settings_menu_y + settings_menu_h + 32 > window_height)
			settings_menu_y = (window_height - (settings_menu_h + 32))
	}
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	// Instant
	if (draw_button_icon("timeline/transitioninstant", buttonsx, buttonsy, 24, 24, curtransition = "instant", icons.EASE_INSTANT, null, transitiondisabled, "tooltip/tl/transition/instant"))
		action_tl_frame_transition("instant")
	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]

    if (draw_button_icon("timeline/editcurve", buttonsx, buttonsy, 24, 24, curtransition = "bezier", icons.EASE_CUSTOM, null, transitiondisabled, ""))
        action_tl_frame_transition("bezier")
    if (app_mouse_box(buttonsx, buttonsy, 24, 24, "place"))
        tip_set("Bezier transition · edit in Keyframe properties", buttonsx, buttonsy, 24, 24)
    slot += 1
    position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
    buttonsx = position[0]
    buttonsy = position[1]

	// Run/Walk cycles
	if (draw_button_icon("timeline/walkcycle", buttonsx, buttonsy, 24, 24, false, icons.WALK_CYCLE, null, !file_exists_lib(timeline_settings_walk_fn), "tooltip/tl/walk"))
		action_tl_load_loop(timeline_settings_walk_fn)

	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	if (draw_button_icon("timeline/runcycle", buttonsx, buttonsy, 24, 24, false, icons.RUN_CYCLE, null, !file_exists_lib(timeline_settings_run_fn), "tooltip/tl/run"))
		action_tl_load_loop(timeline_settings_run_fn)

	slot += 1
	position = tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
	buttonsx = position[0]
	buttonsy = position[1]
	timeline_settings_w = 0
	timeline_settings_right_w = 0
}

/// Deterministic toolbar wrapping, with pages when the dock is too short for all rows.
function tab_timeline_header_layout(width, height, listwidth, advanced)
{
	var columns = max(1, floor((width - 8) / 28));
	var timecells = min(max(0, ceil(min(listwidth, 196) / 28)), max(0, columns - 4));
	var controls = advanced ? 29 : 28;
	var fullrows = max(1, ceil((timecells + controls) / columns));
	var maxrows = max(1, floor((height - 80) / 32));
	if (fullrows <= maxrows || columns < 2)
		return [fullrows * 32, columns, timecells, columns * fullrows, 1, 0];
	var nav = min(2, columns - 1);
	columns -= nav;
	timecells = min(timecells, max(0, columns - 4));
	var capacity = columns * maxrows;
	return [maxrows * 32, columns, timecells, capacity, max(1, ceil((timecells + controls) / capacity)), nav];
}

function tab_timeline_header_position(slot, firstslot, capacity, columns, headerx, headery, headerw)
{
	var offset = slot - firstslot;
	if (offset < 0 || offset >= capacity)
		return [headerx + headerw + 4096, headery];
	return [headerx + 4 + (offset mod columns) * 28, headery + 4 + floor(offset / columns) * 32];
}
