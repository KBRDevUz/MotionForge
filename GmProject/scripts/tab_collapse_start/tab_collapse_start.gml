function tab_collapse_start()
{
	collapse_groups++
	
	draw_box(dx + 3, dy, 1, min(24, max(0, content_y + content_height - dy)), false, c_border, a_border * .75)
	
	dx += 16
	dw -= 16
	
	dy += collapse_ani * 8
}
