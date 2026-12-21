// Export-owned brand layer. It is never a timeline object, project setting,
// or custom watermark texture. Choose once per project, not per movie frame.
function render_watermark_prepare()
{
    var index = mod_fix(string_length(app.project_name),3);
    if (render_brand_sprite != null && sprite_exists(render_brand_sprite) && render_brand_index = index)
        return true
    if (render_brand_sprite != null && sprite_exists(render_brand_sprite))
        sprite_delete(render_brand_sprite)
    render_brand_sprite = null
    render_brand_index = -1
    var fn = data_directory + "Render/Brand" + string(index) + ".png";
    if (file_exists_lib(fn))
    {
        render_brand_sprite = sprite_add_lib(fn)
        if (sprite_exists(render_brand_sprite))
        {
            sprite_set_texture_page(render_brand_sprite,false)
            render_brand_index = index
            return true
        }
    }
    log("Export branding asset missing or unreadable",fn)
    return false
}

function render_watermark_image(xx = 0, yy = 0, wid = null, hei = null)
{
    if (render_brand_sprite = null || !sprite_exists(render_brand_sprite))
        return false
    if (wid = null || hei = null)
    {
        wid = render_width
        hei = render_height
    }
    if (wid <= 0 || hei <= 0)
        return false
    var sw = sprite_get_width(render_brand_sprite), sh = sprite_get_height(render_brand_sprite);
    var scale = min(wid*0.40/max(1,sw),hei*0.034/max(1,sh));
    var pad = max(2,round(min(wid,hei)*0.021));
    var oldfilter = gpu_get_tex_filter();
    gpu_set_texfilter(true)
    gpu_set_blendmode_ext_sepalpha(bm_src_alpha,bm_inv_src_alpha,bm_one,bm_inv_src_alpha)
    draw_sprite_ext(render_brand_sprite,0,xx+pad,yy+hei-pad-sh*scale,scale,scale,0,c_white,1)
    gpu_set_blendmode(bm_normal)
    gpu_set_texfilter(oldfilter)
    return true
}

// The only export writer calls this after final sampling and all camera
// effects. The surface is the actual image/video source, including alpha.
function render_watermark_export(target)
{
    if (!surface_exists(target) || !render_watermark_prepare())
        return false
    var ok = false;
    surface_set_target(target)
    {
        // Explicit 2D render-camera projection for the actual output dimensions.
        render_set_projection_ortho(0,0,surface_get_width(target),surface_get_height(target),0)
        gpu_set_ztestenable(false)
        gpu_set_colorwriteenable(true,true,true,true)
        ok = render_watermark_image(0,0,surface_get_width(target),surface_get_height(target))
    }
    surface_reset_target()
    camera_apply(cam_window)
    return ok
}
