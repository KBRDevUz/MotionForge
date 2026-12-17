function window_draw_export()
{
    // Preview is presentation-only. Rendering and encoding continue at the same quality.
    if (keyboard_check_pressed(ord("P")))
        setting_export_preview = !setting_export_preview
    if (!export_update()) return 0;

    var movie = window_state = "export_movie";
    var usesamples = movie ? exportmovie_renderer = e_renderer.REALISTIC : popup_exportimage.renderer = e_renderer.REALISTIC;
    var totalframes = movie ? max(1, ceil(((exportmovie_marker_end - exportmovie_marker_start) / max(1, project_tempo)) * exportmovie_framespersecond)) : 1;
    var samples = usesamples ? max(1, project_render_samples) : 1;
    var totalwork = totalframes * samples;
    var doneframes = movie ? clamp(exportmovie_frame, 0, totalframes) : 0;
    // Image progress uses samples. Movie progress includes partial sampling of the current frame.
    var completed = clamp(export_sample, 0, totalwork);
    var perc = completed / totalwork;
    var now = get_timer();
    var elapsed = max(0, (now - export_progress_start - export_progress_pause) / 1000000);
    if (now - export_eta_poll >= 750000)
    {
        var duration = (now - export_eta_poll) / 1000000;
        var instantaneous = max(0, completed - export_eta_work) / max(.001, duration);
        export_eta_rate = export_eta_rate <= 0 ? instantaneous : lerp(export_eta_rate, instantaneous, .30)
        export_eta_work = completed
        export_eta_poll = now
    }
    var rate = export_eta_rate > 0 ? export_eta_rate : (elapsed >= .5 ? completed / elapsed : 0);
    var remainingseconds = export_estimated_seconds(totalwork, completed, rate);
    var eta = remainingseconds >= 0 ? export_clock(remainingseconds) : "Calculating…";
    // Size is actual bytes already written (PNG sequence sums only successfully saved frames).
    if (movie && exportmovie_format != "png" && now - export_bytes_poll >= 500000)
    {
        export_bytes_written = file_exists_lib(export_filename) ? max(0, file_get_size(export_filename)) : 0
        export_bytes_poll = now
    }
    var estimate = movie && doneframes > 0 && export_bytes_written > 0 ?
        export_size(export_bytes_written * totalframes / doneframes) : "—";
    var bytecaption = movie ? export_size(export_bytes_written) : "Not written yet";
    var currentunits = usesamples ? "Sample " + string(clamp(render_samples, 1, samples)) + " / " + string(samples) : "";
    var resolution = movie && exportmovie_format != "png" ? string(exportmovie_width) + " × " + string(exportmovie_height) :
        string(project_video_width) + " × " + string(project_video_height);
    var outputinfo = resolution + (movie ? " · " + string(exportmovie_framespersecond) + " FPS · " + string_upper(exportmovie_format) : "");
    var title = movie ? text_get("export_movie/title") : text_get("export_image/title");
    window_taskbar_progress_value_set(perc)
    window_set_caption(string_format(perc * 100, 0, 1) + "% - MotionForge")

    content_x = 0
    content_y = 0
    content_width = window_width
    content_height = window_height
    draw_clear(c_level_middle)
    var margin = window_width < 460 ? 8 : 24;
    var cardw = max(1, min(960, window_width - margin * 2));
    var cardx = floor((window_width - cardw) / 2);
    var inner = max(1, cardw - 32);
    var xx = cardx + 16;
    var columns = inner >= 480 ? 3 : (inner >= 165 ? 2 : 1);
    var rows = ceil(6 / columns);
    var rowheight = clamp(floor((window_height - 120) / rows), 28, 44);
    var statsh = rows * rowheight;
    var previewh = setting_export_preview ? max(0, min(440, window_height - (180 + statsh))) : 0;
    var shortwindow = window_height < 158 + statsh;
    var cardh = min(window_height, 158 + statsh + previewh);
    var yy = max(0, floor((window_height - cardh) / 2));
    draw_control_surface(cardx, yy, cardw, cardh, c_level_top, c_border, a_border, 1, 10)
    clip_begin(cardx, yy, cardw, cardh)
    draw_set_font(font_heading_big)
    draw_label(string_limit(title, inner * .62), xx, yy + 21, fa_left, fa_middle, c_text_main, 1, font_heading_big)
    draw_label(string_format(perc * 100, 0, 1) + "%", xx + inner, yy + 21, fa_right, fa_middle, c_accent, 1, font_heading_big)
    draw_set_font(font_caption)
    draw_label(string_limit(outputinfo, inner), xx, yy + 43, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
    draw_loading_bar(xx, yy + 56, inner, 8, perc, "", "")
    var top = yy + 72;
    if (previewh > 0 && surface_exists(export_surface))
    {
        draw_control_surface(xx, top, inner, previewh, c_input_background, c_border, a_border, 1, 6)
        gpu_set_tex_filter(true)
        draw_surface_box_center(export_surface, xx + 2, top + 2, max(1, inner - 4), max(1, previewh - 4))
        gpu_set_tex_filter(false)
    }
    top += previewh
    var labels = ["Elapsed", "Remaining (est.)", movie ? "Completed frames" : "Completed samples", "Written size", "Final size (est.)", "Speed"];
    var values = [export_clock(floor(elapsed)), eta, movie ?
        string(doneframes) + " / " + string(totalframes) : string(completed) + " / " + string(totalwork), bytecaption, estimate,
        rate > 0 ? string_format(rate, 0, 2) + (usesamples ? " samples/s" : " frames/s") : "—"];
    var cell = max(1, floor((inner - (columns - 1) * 6) / columns));
    for (var i = 0; i < 6; i++)
    {
        var sx = xx + (i mod columns) * (cell + 6);
        var sy = top + (i div columns) * rowheight;
        draw_control_surface(sx, sy + 3, cell, max(1, rowheight - 4), c_level_middle, c_border, a_border * .5, 1, 5)
        draw_set_font(font_caption)
        draw_label(string_limit(labels[i], max(1, cell - 12)), sx + 6, sy + min(12, rowheight / 3), fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
        draw_set_font(font_value)
        draw_label(string_limit(values[i], max(1, cell - 12)), sx + 6, sy + min(29, rowheight - 10), fa_left, fa_middle, c_text_main, 1, font_value)
    }
    top += statsh
    var remaining = movie ? string(max(0, totalframes - doneframes)) + " frames left" : string(max(0, totalwork - completed)) + " samples left";
    if (currentunits != "") remaining += " · " + currentunits;
    draw_set_font(font_caption)
    draw_label(string_limit(remaining, inner), xx, top + 13, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_caption)
    if (!shortwindow)
        draw_label(string_limit(export_filename, inner), xx, top + 31, fa_left, fa_middle, c_text_tertiary, a_text_tertiary, font_caption)
    clip_end()

    // Fixed footer stays usable even in a short window.
    var foot = min(window_height - 39, top + 43);
    content_mouseon = true
    dw = inner
    draw_box(cardx + 1, max(0, foot - 2), max(1, cardw - 2), 40, false, c_level_top, 1)
    var stopw = min(134, max(70, inner * .4));
    if (draw_button_label("export/progress/stop", xx + inner - stopw, max(0, foot), stopw, null, e_button.NORMAL, null, e_anchor.LEFT, false, 8, "Stop render"))
    {
        window_taskbar_progress_state_set(e_window_taskbar_state.PAUSED)
        if (export_confirm_stop()) return 0;
    }
    if (inner >= stopw + 94)
    {
        if (draw_button_label("export/progress/preview", xx, max(0, foot), min(220, inner - stopw - 6), null,
            setting_export_preview ? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT, false, 8,
            setting_export_preview ? "Hide preview (P)" : "Show preview (P)"))
            setting_export_preview = !setting_export_preview
    }
}

// Output size and time are independent of the current UI or translation language.
function export_size(bytes)
{
    if (bytes >= 1073741824) return string_format(bytes / 1073741824, 0, 2) + " GiB";
    if (bytes >= 1048576) return string_format(bytes / 1048576, 0, 2) + " MiB";
    if (bytes >= 1024) return string_format(bytes / 1024, 0, 2) + " KiB";
    return string(floor(max(0, bytes))) + " B"
}

function export_clock(seconds)
{
    seconds = floor(max(0, seconds))
    var hours = seconds div 3600;
    var minutes = (seconds div 60) mod 60;
    var remainder = seconds mod 60;
    return string(hours) + ":" + (minutes < 10 ? "0" : "") + string(minutes) + ":" +
        (remainder < 10 ? "0" : "") + string(remainder)
}


function export_estimated_seconds(total, completed, rate)
{
    if (total <= 0 || completed <= 0 || rate <= 0) return -1;
    return max(0, ceil((total - completed) / rate))
}
