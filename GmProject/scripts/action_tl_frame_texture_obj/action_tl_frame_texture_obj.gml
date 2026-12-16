function action_tl_frame_texture_obj(object)
{
	tl_value_set_start(action_tl_frame_texture_obj, false)
	tl_value_set(e_value.TEXTURE_OBJ, object, false)
	tl_value_set_done()
}

// Native model texture browser; import through the usual resource/history path,
// then assign the selected channel using the normal keyframe editor.
function action_tl_frame_model_tex_browse_channel(vid)
{
	var fn = file_dialog_open_image();
	if (!file_exists_lib(fn) || !project_ensure_workspace())
		return 0
	
	var res = action_res_image_load(fn, e_res_type.TEXTURE);
	if (!instance_exists(res) || !res.ready)
		return 0
	
	tl_value_set_start(action_tl_frame_model_tex_browse_channel, false)
	tl_value_set(vid, res, false)
	tl_value_set_done()
}

function action_tl_frame_model_tex_browse()
{
	action_tl_frame_model_tex_browse_channel(e_value.TEXTURE_OBJ)
}

function action_tl_frame_model_tex_material_browse()
{
	action_tl_frame_model_tex_browse_channel(e_value.TEXTURE_MATERIAL_OBJ)
}

function action_tl_frame_model_tex_normal_browse()
{
	action_tl_frame_model_tex_browse_channel(e_value.TEXTURE_NORMAL_OBJ)
}
