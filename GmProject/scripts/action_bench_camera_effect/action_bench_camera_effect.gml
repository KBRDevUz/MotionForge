/// @arg effecttype

function action_bench_camera_effect(fxtype)
{
	app.bench_settings.camera_effect_type = fxtype
	bench_settings.camera_effect_show = true
	if (fxtype = e_cam_fx.FROZEN_GLASS)
		render_frozen_glass_prepare()
}
