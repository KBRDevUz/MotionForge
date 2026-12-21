/// @desc Renders a seemingly infinite plane with a repeated texture.

function render_world_ground()
{
	if (!env_ground_show)
		return 0
	
	if (render_mode = e_render_mode.SCENE_TEST)
		render_set_uniform_color(e_uniform.REPLACE_COLOR, c_white, 1)
	
	if (render_fast_pass)
		return render_world_ground_fast()

	world_raycast_set_tl(0)

	var materialres, normalres, res, hasmat, hasnorm, snow, wet;
	snow = app.env_weather_roof_snow ? 0 : weather_ground_snow()
	wet = weather_ground_wetness() * (1 - snow)
	materialres = res_eval(env_ground_tex_material, e_texture_channel.MATERIAL)
	normalres = res_eval(env_ground_tex_normal, e_texture_channel.NORMAL)
	res = res_eval(env_ground_tex)
	hasmat = (materialres.type != e_res_type.PACK || materialres.pack_has_materials) &&
		(env_ground_material_ani ? env_ground_ani_texture_material[0] != null : env_ground_texture_material != null)
	hasnorm = (normalres.type != e_res_type.PACK || normalres.pack_has_normals) &&
		(env_ground_normal_ani ? env_ground_ani_texture_normal[0] != null : env_ground_texture_normal != null)
	// Surface weather supplies the ground material while active, including imported maps
	if (snow > 0 || wet > 0)
		hasmat = false
	
	render_apply_res(res)
	
	// Blend
	var blend, iswater, waterreflections, frozen;
	blend = block_texture_get_blend(env_ground_name, env_ground_tex)
	blend = merge_color(blend, c_black, wet * 0.25)
	iswater = (env_ground_name = "block/water_flow" || env_ground_name = "block/water_still")
	frozen = iswater && render_weather_enabled && render_background && app.env_weather_climate[3] <= 0
	if (frozen)
		blend = merge_color(blend, make_color_rgb(175, 215, 240), 0.75)
	waterreflections = (iswater && !frozen && app.project_render_water_reflections)
	
	// Shading
	render_set_uniform_int(e_uniform.IS_GROUND, 1)
	render_set_uniform_color(e_uniform.BLEND_COLOR, blend, 1)
	render_set_uniform_int(e_uniform.COLORS_EXT, snow > 0)
	render_set_uniform_color(e_uniform.MIX_COLOR, c_white, snow)
	render_set_uniform_color(e_uniform.GLOW_COLOR, c_black, 1)
	render_set_uniform_int(e_uniform.GLOW, 0)
	render_set_uniform_int(e_uniform.GLOW_TEXTURE, 0)
	render_set_uniform_int(e_uniform.FOG_SHOW, fog_shader_mode(app.env_fog_show))
	render_set_uniform_int(e_uniform.IS_WATER, waterreflections)
	render_set_uniform_int(e_uniform.MATERIAL_FORMAT, hasmat ? materialres.material_format : e_material.FORMAT_NONE)

	render_set_uniform(e_uniform.METALLIC, 0)
	render_set_uniform(e_uniform.ROUGHNESS, waterreflections ? app.project_render_water_roughness : (frozen ? 0.3 : lerp(1, 0.12, wet)))
	render_set_uniform(e_uniform.EMISSIVE, 0)
	render_set_uniform(e_uniform.NORMAL_STRENGTH, 1 - snow)
	
	// Texture
	shader_texture_filter_mipmap = app.project_render_texture_filtering
	
	if (env_ground_ani)
		render_set_texture(res, env_ground_ani_texture[block_texture_get_frame()])
	else
		render_set_texture(res, env_ground_texture)
	
	if (!hasmat)
		render_set_texture(null, 0, e_texture_channel.MATERIAL)
	else if (env_ground_material_ani)
		render_set_texture(materialres, env_ground_ani_texture_material[block_texture_get_frame()], e_texture_channel.MATERIAL)
	else
		render_set_texture(materialres, env_ground_texture_material, e_texture_channel.MATERIAL)
	
	if (!hasnorm)
		render_set_texture(null, 0, e_texture_channel.NORMAL)
	else if (env_ground_normal_ani)
		render_set_texture(normalres, env_ground_ani_texture_normal[block_texture_get_frame()], e_texture_channel.NORMAL)
	else
		render_set_texture(normalres, env_ground_texture_normal, e_texture_channel.NORMAL)
	
	// Submit ground mesh at an offset from the camera
	var sheet, groundscale, groundsquare, xo, yo;
	sheet = minecraft_assets_block_texture_picker_slot_decode(env_ground_slot)[0]
	groundscale = (sheet >= 0 && sheet < e_block_sheet.static_amount ? (block_size_list[sheet] / block_size) : 1)
	groundsquare = block_size * groundscale
	xo = (cam_from[X] div groundsquare) * groundsquare
	yo = (cam_from[Y] div groundsquare) * groundsquare
	
	vbuffer_render(env_ground_vbuffer, point3D(xo, yo, weather_ground_height()), point3D(0, 0, 90), point3D(block_size / 16 * groundscale, block_size / 16 * groundscale, 1))
	
	world_raycast_set_tl(noone)

	// Reset
	render_set_uniform_int(e_uniform.IS_GROUND, 0)
	render_set_uniform_int(e_uniform.COLORS_EXT, 0)
	render_set_uniform_color(e_uniform.MIX_COLOR, c_black, 0)
	
	if (iswater)
	{
		render_set_uniform(e_uniform.ROUGHNESS, 1)
		render_set_uniform_int(e_uniform.IS_WATER, 0)
	}
	
	shader_texture_filter_mipmap = false
}
