/// @arg basesurface

function render_fx_overlay(prevsurf)
{
	var resultsurf = render_high_get_apply_surface();
	
	surface_set_target(resultsurf)
	{
		draw_clear_alpha(c_black, 0)
		
		if (render_camera_colors)
		{
			render_shader_obj = shader_map[?shader_color_camera]
			with (render_shader_obj)
				shader_use()
			draw_surface_exists(prevsurf, 0, 0)
			with (render_shader_obj)
				shader_clear()
		}
		else
			draw_surface_exists(prevsurf, 0, 0)
		
		// Ice is composited after the camera color pass and before the watermark.
		if (render_camera_frost)
			render_frozen_glass()

		if (render_watermark)
		{
			gpu_set_blendmode(bm_normal)
			render_watermark_image()
		}
	}
	surface_reset_target()
	
	return resultsurf
}

// Load before the post-processing target is bound, to avoid disrupting the
// framebuffer during the first render. A broken install never paints a dummy.
function render_frozen_glass_prepare()
{
    if (render_frost_sprite != null && sprite_exists(render_frost_sprite))
        return true
    if (render_frost_warned)
        return false
    var fn = data_directory + "Render/FrozenGlass.png";
    if (file_exists_lib(fn))
    {
        render_frost_sprite = sprite_add_lib(fn)
        if (sprite_exists(render_frost_sprite))
        {
            sprite_set_texture_page(render_frost_sprite,false)
            return true
        }
    }
    log("Frozen Glass: bundled texture is missing or unreadable",fn)
    render_frost_warned = true
    return false
}

function render_frozen_glass()
{
    if (render_frost_sprite = null || !sprite_exists(render_frost_sprite))
        return 0
    var opacity = clamp(render_camera_effects[e_value.CAM_FX_FROST_OPACITY],0,1);
    var opening = clamp(render_camera_effects[e_value.CAM_FX_FROST_OPENING],1,2);
    var width = render_width*opening, height = render_height*opening;
    var sx = width/max(1,sprite_get_width(render_frost_sprite)), sy = height/max(1,sprite_get_height(render_frost_sprite));
    var color = render_camera_effects[e_value.CAM_FX_FROST_TINT];
    // Straight-alpha source-over, including the alpha channel of transparent
    // PNG renders. The supplied central alpha=0 leaves the base untouched.
    gpu_set_blendmode_ext_sepalpha(bm_src_alpha,bm_inv_src_alpha,bm_one,bm_inv_src_alpha)
    draw_sprite_ext(render_frost_sprite,0,round((render_width-width)/2),round((render_height-height)/2),sx,sy,0,color,opacity)
    gpu_set_blendmode_ext(bm_one,bm_zero)
}
