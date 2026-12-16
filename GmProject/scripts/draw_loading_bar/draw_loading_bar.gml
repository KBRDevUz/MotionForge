/// @arg x
/// @arg y
/// @arg width
/// @arg height
/// @arg percent
/// @arg text
/// @arg [hinttext]

function draw_loading_bar(xx, yy, wid, hei, perc, text, hinttext = "")
{
	perc = clamp(perc, 0, 1)
	if (text != "" || hinttext != "")
	{
		// Keep long resource filenames from overlapping the stage or percentage
		draw_set_font(font_value)
		var hintwid = hinttext = "" ? 0 : min(string_width(hinttext), wid * 0.45);
		yy += 8
		clip_begin(xx, yy - 10, max(1, wid - hintwid - 12), 22)
		draw_label(text, xx, yy, fa_left, fa_center, c_text_main, a_text_main, font_value)
		clip_end()
		clip_begin(xx + wid - hintwid, yy - 10, max(1, hintwid), 22)
		draw_label(hinttext, xx + wid, yy, fa_right, fa_center, c_text_secondary, a_text_secondary, font_value)
		clip_end()
		yy += 16
	}
	
	draw_control_surface(xx, yy, wid, hei, c_input_background, c_border, a_border, 1, hei / 2)
	draw_button_surface(xx + 2, yy + 2, max(0, (wid - 4) * perc), max(1, hei - 4), c_accent, 1, hei / 2)
}
