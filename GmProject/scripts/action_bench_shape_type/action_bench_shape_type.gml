function action_bench_shape_type(type)
{
	if (!history_undo && !history_redo)
		history_set_var(action_bench_shape_type, bench_settings.shape_type, type, true)
	
	bench_settings.shape_type = type
	bench_settings.type = shape_base_template(type)
    bench_settings.shape_profile = type >= e_shape_type.TORUS ? type : 0
	bench_settings.preview.update = true
	
	with (bench_settings)
		temp_update_shape()
}
