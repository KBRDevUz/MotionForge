function bench_draw_settings_shape()
{
	bench_buttons_bottom = false

	content_capwid = text_caption_width("bench/shape_tex", "bench/shape_tex_material", "bench/shape_tex_normal")
	
	var shape, listh;
	shape = bench_settings.shape_type
	listh = bench_get_list_height()
	
	tab_control(listh)
	// Generate only when the selector is actually visible; reuse the mesh previews.
	if (dy + tab_control_h > content_y && dy < content_y + content_height)
		bench_shape_thumbnails_require()
	sortlist_draw(bench_settings.shape_list, dx, dy, dw, tab_control_h, shape, false, text_get("bench/shape_type"), null, bench_settings.shape_thumbnail_surfaces)
	tab_next()

    if (shape >= e_shape_type.TORUS)
    {
        var ratio = round(clamp(bench_settings.shape_profile_ratio, .05, shape = e_shape_type.TORUS ? .48 : .9) * 100);
        tab_control(20)
        draw_label(shape = e_shape_type.TORUS ? "Tube thickness" : "Capsule length", dx, dy + 10, fa_left, fa_middle, c_text_secondary, 1, font_label)
        tab_next()
        tab_control_button_label()
        var third = floor((dw - 8) / 3);
        if (draw_button_label("bench/shape/less", dx, dy, third, null, e_button.NORMAL, null, e_anchor.LEFT, false, 3, "−")) action_bench_shape_ratio(-.05, true);
        if (draw_button_label("bench/shape/reset", dx + third + 4, dy, third, null, e_button.NORMAL, null, e_anchor.LEFT, false, 3, string(ratio) + "%")) action_bench_shape_ratio(.3, false);
        if (draw_button_label("bench/shape/more", dx + 2 * (third + 4), dy, third, null, e_button.NORMAL, null, e_anchor.LEFT, false, 3, "+")) action_bench_shape_ratio(.05, true);
        tab_next()
    }

	// Texture
	var tex = null;
	content_text = text_get("list/none")
	if (bench_settings.shape_tex)
	{
		content_text = bench_settings.shape_tex.display_name
		if (bench_settings.shape_tex.type != e_tl_type.CAMERA)
			tex = bench_settings.shape_tex.texture
	}
	
	draw_button_menu("bench/shape_tex", e_menu.LIST, dx, dy, dw, ui_large_height, bench_settings.shape_tex, content_text, action_bench_shape_tex, false, tex, null, "", null, null, content_capwid)
	dy += (ui_large_height + 8)

	if (type_is_shape(bench_settings.type))
	{
		// Material texture
		content_text = text_get("list/none")
		tex = null
		if (bench_settings.shape_tex_material)
		{
			content_text = bench_settings.shape_tex_material.display_name
			tex = bench_settings.shape_tex_material.texture
		}
		draw_button_menu("bench/shape_tex_material", e_menu.LIST, dx, dy, dw, ui_large_height, bench_settings.shape_tex_material, content_text, action_bench_shape_tex_material, false, tex, null, "", null, null, content_capwid)
		dy += (ui_large_height + 8)

		// Normal texture
		content_text = text_get("list/none")
		tex = null
		if (bench_settings.shape_tex_normal)
		{
			content_text = bench_settings.shape_tex_normal.display_name
			tex = bench_settings.shape_tex_normal.texture
		}
		draw_button_menu("bench/shape_tex_normal", e_menu.LIST, dx, dy, dw, ui_large_height, bench_settings.shape_tex_normal, content_text, action_bench_shape_tex_normal, false, tex, null, "", null, null, content_capwid)
		dy += (ui_large_height + 8)
	}

	// Is mapped
	if (shape = e_shape_type.CUBE ||
		shape = e_shape_type.CYLINDER ||
		shape = e_shape_type.CONE)
	{
		// Advanced mode only
		if (setting_advanced_mode)
		{
			var mappedwid, exportwid;
			draw_set_font(font_label)
			mappedwid = 48 + string_width(text_get("bench/shape_tex_map"))
			exportwid = button_label_width("bench/shape_tex_save_map", icons.TEXTURE_EXPORT)

			if (dw >= mappedwid + exportwid + 8)
			{
				tab_control_button_label()
				draw_checkbox("bench/shape_tex_map", dx, dy + 4, bench_settings.shape_tex_mapped, action_bench_shape_tex_map, "bench/shape_tex_map_tip")
				if (draw_button_label("bench/shape_tex_save_map", dx + dw, dy, exportwid, icons.TEXTURE_EXPORT, e_button.NORMAL, null, e_anchor.RIGHT))
					action_lib_shape_save_map(e_temp_type.CUBE + shape)
				tab_next()
			}
			else
			{
				tab_control_checkbox()
				draw_checkbox("bench/shape_tex_map", dx, dy, bench_settings.shape_tex_mapped, action_bench_shape_tex_map, "bench/shape_tex_map_tip")
				tab_next()

				tab_control_button_label()
				if (draw_button_label("bench/shape_tex_save_map", dx + dw / 2, dy, null, icons.TEXTURE_EXPORT, e_button.NORMAL, null, e_anchor.CENTER))
					action_lib_shape_save_map(e_temp_type.CUBE + shape)
				tab_next()
			}
		}
	}
	else if (shape = e_shape_type.SURFACE)
	{
		tab_control_checkbox()
		draw_checkbox("bench/shape_face_camera", dx, dy, bench_settings.shape_face_camera, action_bench_shape_face_camera)
		tab_next()
	}
}

function action_bench_shape_ratio(value, add)
{
    var next = clamp(bench_settings.shape_profile_ratio * add + value, .05, bench_settings.shape_type = e_shape_type.TORUS ? .48 : .9);
    if (!history_undo && !history_redo)
        history_set_var(action_bench_shape_ratio, bench_settings.shape_profile_ratio, next, true)
    with (bench_settings)
    {
        shape_profile_ratio = next
        temp_update_shape()
        preview.update = true
    }
}

// Render the actual native shape vbuffers, not icons or unrelated images.
// The cache contains seven 64x64 color/depth surfaces and does not touch project objects.
function bench_shape_thumbnails_require()
{
    for (var i = 0; i < e_shape_type.amount; i++)
    {
        if (surface_exists(bench_settings.shape_thumbnail_surfaces[i]))
            continue
        var surf = surface_create(64, 64);
        if (!surface_exists(surf))
            continue
        var tex1 = point2D(0, 0), tex2 = point2D(1, 1), vbuf = null;
        switch (i)
        {
            case e_shape_type.CUBE: vbuf = vbuffer_create_cube(8, tex1, tex2, 1, 1, false, false); break
            case e_shape_type.CONE: vbuf = vbuffer_create_cone(8, tex1, tex2, 1, 1, 32, true, true, false, false); break
            case e_shape_type.CYLINDER: vbuf = vbuffer_create_cylinder(8, tex1, tex2, 1, 1, 32, true, true, false, false); break
            case e_shape_type.SPHERE: vbuf = vbuffer_create_sphere(8, tex1, tex2, 32, true, false); break
            case e_shape_type.SURFACE: vbuf = vbuffer_create_surface(8, tex1, tex2, false); break
            case e_shape_type.TORUS:
            case e_shape_type.CAPSULE: vbuf = vbuffer_create_profile(i, 8, tex1, tex2, 32, true, false, .3); break
        }
        if (vbuf = null)
        {
            surface_free(surf)
            continue
        }
        var oldworld = matrix_get(matrix_world), oldview = matrix_get(matrix_view), oldproj = matrix_get(matrix_projection);
        var oldfrom = proj_from, oldcamfrom = cam_from, oldclip = shader_clip_active;
        var oldalpha = draw_get_alpha(), oldcolor = draw_get_color();
        var oldmode = render_mode, oldfast = render_fast_pass, olddepth = render_depth_pass;
        if (is_cpp())
            oldproj = matrix_multiply(oldproj, matrix_create(vec3(0), vec3(0), vec3(1, -1, 1)))
        if (oldclip)
            clip_end()
        var from = vec3(40, -40, 36);
        surface_set_target(surf)
        {
            draw_clear_alpha(c_black, 0)
            gpu_set_zwriteenable(true)
            gpu_set_ztestenable(true)
            gpu_set_blendmode_ext_sepalpha(bm_src_alpha, bm_inv_src_alpha, bm_one, bm_inv_src_alpha)
            matrix_set(matrix_world, MAT_IDENTITY)
            matrix_set(matrix_view, matrix_create_lookat(from, vec3(0), vec3(0, 0, 1)))
            var proj = matrix_create_ortho(-14, 14, 14, -14, 160, -160);
            if (!is_cpp())
                proj = matrix_multiply(proj, matrix_create(vec3(0), vec3(0), vec3(1, -1, 1)))
            matrix_set(matrix_projection, proj)
            proj_from = from
            cam_from = from
            render_depth_pass = false
            render_preview_start()
            render_world_shape(shape_base_template(i), vbuf, false, [spr_shape, 0, 0])
            with (render_shader_obj)
                shader_clear()
        }
        surface_reset_target()
        vbuffer_destroy(vbuf)
        matrix_set(matrix_world, oldworld)
        matrix_set(matrix_view, oldview)
        matrix_set(matrix_projection, oldproj)
        proj_from = oldfrom
        cam_from = oldcamfrom
        render_mode = oldmode
        render_fast_pass = oldfast
        render_depth_pass = olddepth
        gpu_set_ztestenable(false)
        gpu_set_blendmode(bm_normal)
        draw_set_alpha(oldalpha)
        draw_set_color(oldcolor)
        if (oldclip)
            clip_begin()
        bench_settings.shape_thumbnail_surfaces[@i] = surf
    }
}
