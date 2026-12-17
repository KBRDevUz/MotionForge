function tab_timeline()
{
	var itemh, tlx, tly, tlw, tlh, tlstartpos;
	var headerx, headery, headerw, headerh;
	var barx, bary, barw, barh;
	var listx, listy, listw, listh;
	var markerbarshow, markerbarx, markerbary, markerbarw, markerbarh, markerh;
	var showhorscroll, mouseinmarkers, mouseintl, mouseinnames, mouseinbar, mousetl, listviewh;

	if (place_tl != null && app_mouse_box(content_x, content_y, content_width, content_height, "place") && !popup_mouseon && !toast_mouseon && !context_menu_mouseon)
		place_content_mouseon = "timeline"
	
	markerbarshow = (ds_list_size(timeline_marker_list) > 0) && setting_timeline_show_markers
	
	// Background
	draw_box(content_x, content_y, content_width, content_height, false, c_level_middle, 1)
	draw_divide(content_x, content_y + 1, content_width)
	
	// Init
	itemh = setting_timeline_compact ? 20 : 24
	
	// Header
	headerw = content_width
	var headerlayout = tab_timeline_header_layout(content_width, content_height, max(0, min(timeline.list_width, content_width)), setting_advanced_mode);
    var overviewh = (content_height >= headerlayout[0] + 154 && content_width >= 240) ? 28 : 0;
    headerh = headerlayout[0] + overviewh
	headerx = content_x
	headery = content_y
	
	// Bar
	barw = max(0, content_width - max(0, timeline.list_width))
	barh = 32
	barx = content_x + max(0, min(timeline.list_width, content_width))
	bary = content_y + headerh
	
	// List
	listx = content_x
	listy = content_y + (headerh + barh)
	listw = max(0, min(timeline.list_width, content_width))
	listh = max(0, content_height - (headerh + barh) - (12 * timeline.hor_scroll_tl.needed) - (32 * !setting_timeline_compact))
	
	// Timeline
	showhorscroll = (timeline.hor_scroll.needed && !(timeline_playing && setting_timeline_autoscroll))
	
	tlx = content_x + listw
	tly = content_y + (headerh + barh)
	tlw = max(0, content_width - (12 * timeline.ver_scroll.needed) - listw)
	tlh = max(0, content_height - (headerh + barh) - (12 * showhorscroll))
	
	// Marker bar
	markerbarx = tlx
	markerbary = (content_y + content_height) - ((12 * showhorscroll) + 24)
	markerbarw = tlw
	markerbarh = 24
	
	if (markerbary <= tly || !markerbarshow)
	{
		markerbary += markerbarh
		markerbarh = 0
	}
	
	markerh = max(0, markerbary - tly)
	listviewh = setting_timeline_compact ? tlh : min(tlh, listh)
	
	// Adjust by panel location
	if (tab.panel = panel_map[?"left"] || tab.panel = panel_map[?"left_secondary"])
		tlw = max(0, tlw - 5)
	else if (tab.panel = panel_map[?"right"] || tab.panel = panel_map[?"right_secondary"])
	{
		listx += 5
		listw = max(0, listw - 5)
	}
	
	// Mouse
	mouseinmarkers = false
	mouseintl = false
	mouseinnames = false
	mouseinbar = false
	content_mouseon = false
	
	if (!popup_mouseon && !toast_mouseon && !context_menu_mouseon)
	{
		mouseinmarkers =  app_mouse_box(markerbarx, markerbary, markerbarw, markerbarh)
		mouseintl =		 (app_mouse_box(tlx, tly, tlw, tlh) && !mouseinmarkers)
		mouseinnames =	  app_mouse_box(listx, listy, listw - 5, listh, "place")
		mouseinbar =	  app_mouse_box(barx, bary, barw, barh)
		content_mouseon = app_mouse_box(content_x, content_y, content_width, content_height, "place")
	}
	
	mousetl = floor((mouse_y - tly + floor(timeline.ver_scroll.value)) / itemh)
	if (mousetl >= 0 && mousetl < ds_list_size(tree_visible_list))
		mousetl = tree_visible_list[|mousetl]
	else
		mousetl = null
		
	// Panning
	if (window_busy = "timeline/drag")
	{
		mouse_cursor = cr_size_all
		timeline.hor_scroll.value = clamp(timeline.hor_scroll.value - mouse_dx, 0, floor(max(timeline_length, timeline_marker, timeline_marker_length) * timeline_zoom))
		timeline.ver_scroll.value = clamp(timeline.ver_scroll.value - mouse_dy, 0, max(0, (ds_list_size(tree_visible_list) + 1) * itemh - listviewh))

		if (!mouse_middle)
		{
			timeline.hor_scroll.value = snap(timeline.hor_scroll.value, timeline.hor_scroll.snap_value)
			timeline.ver_scroll.value = snap(timeline.ver_scroll.value, timeline.ver_scroll.snap_value)
			window_busy = ""
		}

		timeline.hor_scroll.value_goal = timeline.hor_scroll.value
		timeline.ver_scroll.value_goal = timeline.ver_scroll.value
	}
	
	// Auto scrolling
	var verscrollspeed, horscrollspeed;
	verscrollspeed = 8
	horscrollspeed = 15
	
	if (window_busy = "timeline/move" || window_busy = "timeline/select" || (window_busy = "place" && mouseinnames))
	{
		if (mouse_y < tly + 6)
			timeline.ver_scroll.value -= verscrollspeed
		
		if (mouse_y > tly + tlh - 6)
			timeline.ver_scroll.value += verscrollspeed
		
		timeline.ver_scroll.value = max(0, timeline.ver_scroll.value)
		timeline.ver_scroll.value_goal = timeline.ver_scroll.value
	}
	
	if (window_busy = "timeline/select_keyframes" ||
		window_busy = "timeline/move_keyframes" ||
		window_busy = "timeline/create_region" ||
		window_busy = "timeline/set_region_start" ||
		window_busy = "timeline/set_region_end" ||
		window_busy = "timeline/resize_sounds" ||
		window_busy = "timeline/set_sound_end" ||
		window_busy = "timeline/move_marker")
	{
		if (mouse_x < tlx)
			timeline.hor_scroll.value -= horscrollspeed
		
		if (mouse_x > tlx + tlw - 6)
			timeline.hor_scroll.value += horscrollspeed
		
		if (window_busy != "timeline/move_marker" &&
			window_busy != "timeline/create_region" &&
			window_busy != "timeline/set_region_start" &&
			window_busy != "timeline/set_region_end")
		{
			if (mouse_y < tly + 6)
				timeline.ver_scroll.value -= verscrollspeed
			
			if (mouse_y > tly + tlh - 6)
				timeline.ver_scroll.value += verscrollspeed
		}
		
		timeline.ver_scroll.value = max(0, timeline.ver_scroll.value)
		timeline.hor_scroll.value = max(0, timeline.hor_scroll.value)
		timeline.ver_scroll.value_goal = timeline.ver_scroll.value
		timeline.hor_scroll.value_goal = timeline.hor_scroll.value
	}
	
	timeline_list_first = floor(timeline.ver_scroll.value / itemh)
	timeline_list_visible = floor(listviewh / itemh)
	
	tlstartpos = timeline.hor_scroll.value / timeline_zoom
	if (timeline_marker < tlstartpos || timeline_marker > tlstartpos + tlw / timeline_zoom)
		timeline_insert_pos = tlstartpos
	else
		timeline_insert_pos = timeline_marker

	timeline_mouse_pos = max(0, round((mouse_x - tlx + timeline.hor_scroll.value) / timeline_zoom))
	timeline_zoom_button = 0
	
	tip_position = "top"
	
	// Header
    tab_timeline_header(headerx, headery, headerw, headerlayout[0], headerlayout)
    if (overviewh > 0 && tlw >= 60)
        tab_timeline_overview(content_x, content_y + headerlayout[0], content_width, overviewh, listw, tlw)
    else if (window_busy = "timeline/overview")
        window_busy = ""
	if (content_height <= headerh + barh) return 0;
	
	// Background
	tab_timeline_background(tlx, tly, tlw, tlh, itemh, mouseinnames, mousetl)
	
	// Timeline bar
	tab_timeline_bar(barx, bary, barw, barh, headerh, listw, tlx, tly, tlw, tlh, itemh, markerh)
	
	// Keyframes
	tab_timeline_keyframes(tlx, tly, tlw, tlh, itemh, tlstartpos, mouseintl, mousetl)
	
	// Markers
	tab_timeline_markers(tlx, tly, tlw, bary, barw, barh, markerh, markerbarx, markerbary, markerbarw, markerbarh)
	
	// List
	tab_timeline_list(listx, listy, listw, listh, tlx, tly, tlw, tlh, bary, barh, headerh, itemh, mouseinnames, mousetl)
	
	tip_position = "bottom"
	
	// Update shortcut bar
	if (content_mouseon)
	{
		shortcut_bar_state = "timeline"
		
		if (mouseintl)
			shortcut_bar_state = "timeline/keyframes"
		
		if (mouseinnames)
			shortcut_bar_state = "timeline/names"
		
		if (mouseinbar)
			shortcut_bar_state = "timeline/bar"
		
		if (window_busy = "timeline/scale_keyframes")
			shortcut_bar_state = "timeline/scale"
		
		window_scroll_focus = string(timeline.ver_scroll)
		
		if (keyboard_check(vk_shift))
		{
			if (mouseinnames)
				window_scroll_focus = string(timeline.hor_scroll_tl)
			else
				window_scroll_focus = string(timeline.hor_scroll)
		}
		
		if (keyboard_check(vk_control))
			window_scroll_focus = "timeline/zoom"
	}
}


// A bounded overview of the animation, selection region and visible time range.
// Clicking/dragging the navigator pans the timeline without changing the playhead.
function tab_timeline_overview(xx, yy, wid, hei, listwid, visiblewid)
{
    if (visiblewid < 60 || wid <= listwid + 60) return 0;
    if (timeline_playing && setting_timeline_autoscroll && window_busy = "timeline/overview") window_busy = "";
    draw_box(xx, yy, wid, hei, false, c_level_middle, 1)
    draw_box(xx, yy + hei - 1, wid, 1, false, c_border, a_border)
    draw_set_font(font_caption)
    if (listwid >= 42)
    {
        clip_begin(xx, yy, listwid, hei)
        draw_label(string_limit(string(ds_list_size(tree_visible_list)) + " tracks", max(1, listwid - 12)), xx + 6, yy + hei / 2, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
        clip_end()
    }
    var mapx = xx + listwid + 6;
    var mapw = max(1, wid - listwid - 44);
    var mapy = yy + 6;
    var maph = hei - 12;
    var extent = max(1, timeline_length, timeline_marker, timeline_marker_length);
    var bounds = timeline_overview_bounds(extent, visiblewid, timeline_zoom, timeline.hor_scroll.value);
    var viewing = bounds[0], span = bounds[1], left = bounds[2];
    draw_control_surface(mapx, mapy, mapw, maph, c_input_background, c_border, a_border, 1, 5)

    if (timeline_region_start != null)
    {
        var from = clamp(timeline_region_start / span, 0, 1);
        var to = clamp(timeline_region_end / span, from, 1);
        draw_button_surface(mapx + from * mapw, mapy + 2, (to - from) * mapw, maph - 4, c_accent_overlay, a_accent_overlay, 3)
    }
    // Markers use bounded work even with very large projects
    var count = ds_list_size(timeline_marker_list);
    var stride = max(1, ceil(count / 128));
    for (var i = 0; i < count; i += stride)
    {
        var marker = timeline_marker_list[|i].pos;
        var mx = mapx + clamp(marker / span, 0, 1) * (mapw - 2);
        draw_box(mx, mapy + 3, 1, maph - 6, false, c_text_tertiary, .75)
    }
    var vx = mapx + left / span * mapw;
    var vw = min(mapw - (vx - mapx), viewing / span * mapw);
    draw_control_surface(vx, mapy + 1, max(1, vw), max(1, maph - 2), c_accent_overlay, c_accent, .9, .6, 4)
    var play = mapx + clamp(timeline_marker / span, 0, 1) * (mapw - 2);
    draw_box(play, mapy + 1, 2, maph - 2, false, c_accent, 1)

    content_mouseon = app_mouse_box(xx, yy, wid, hei, "place") && !popup_mouseon && !toast_mouseon && !context_menu_mouseon;
    var canpan = content_mouseon && !(timeline_playing && setting_timeline_autoscroll) && app_mouse_box(mapx, mapy - 4, mapw, maph + 8);
    if (canpan && window_busy = "")
    {
        mouse_cursor = cr_handpoint
        tip_set("Drag to pan the timeline", mapx, mapy, mapw, maph)
        if (mouse_left_pressed)
        {
            window_busy = "timeline/overview"
            window_focus = "timeline"
        }
    }
    if (window_busy = "timeline/overview")
    {
        if (mouse_left)
        {
            var position = clamp((mouse_x - mapx) / mapw * span - viewing / 2, 0, extent);
            timeline.hor_scroll.value = position * timeline_zoom
            timeline.hor_scroll.value_goal = timeline.hor_scroll.value
        }
        else
        {
            window_busy = ""
            app_mouse_clear()
        }
    }
    var fitx = xx + wid - 32;
    if (draw_button_icon("timeline/fit_all", fitx, yy + 2, 24, 24, false, icons.ZOOM_OUT, null, timeline_playing || window_busy != "", ""))
    {
        timeline_zoom = clamp((visiblewid - 12) / extent, .25, 32)
        timeline_zoom_goal = timeline_zoom
        timeline.hor_scroll.value = 0
        timeline.hor_scroll.value_goal = 0
    }
    if (content_mouseon && app_mouse_box(fitx, yy + 2, 24, 24, "place"))
        tip_set("Fit animation to available width", fitx, yy + 2, 24, 24)
}

function timeline_overview_bounds(extent, width, zoom, scroll)
{
    var viewing = max(1, width) / max(.25, zoom);
    var span = max(1, extent) + viewing;
    var left = clamp(scroll / max(.25, zoom), 0, max(1, extent));
    return [viewing, span, left]
}
