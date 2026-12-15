function action_camera_cinematic_select(preset)
{
	app.frame_editor.camera.cinematic_preset = clamp(floor(preset), 0, 7);
}

function action_camera_cinematic_duration(value, add)
{
	var settings = app.frame_editor.camera;
	settings.cinematic_duration = clamp(settings.cinematic_duration * add + value, 0.1, 30);
}

function action_camera_cinematic_distance(value, add)
{
	var settings = app.frame_editor.camera;
	settings.cinematic_distance = clamp(settings.cinematic_distance * add + value, 0.01, 100000);
}

function action_camera_cinematic_squeeze(value, add)
{
	tl_value_set_start(action_camera_cinematic_squeeze, true);
	tl_value_set(e_value.CAM_LENS_SQUEEZE, value, add);
	tl_value_set_done();
}

function action_camera_cinematic_lens(preset)
{
	var ratios = [1, 1.33, 2];
	tl_value_set_start(action_camera_cinematic_lens, false);
	tl_value_set(e_value.CAM_LENS_SQUEEZE, ratios[clamp(floor(preset), 0, 2)], false);
	tl_value_set_done();
}

function action_camera_cinematic_shake_seed(value, add)
{
	tl_value_set_start(action_camera_cinematic_shake_seed, true);
	tl_value_set(e_value.CAM_FX_SHAKE_SEED, value, add);
	tl_value_set_done();
}

/// @desc Presets use the existing camera effect, retaining keyframes and undo support
function action_camera_cinematic_shake_preset(preset)
{
	var strengths = [vec3(0), vec3(0.18, 0.12, 0.08), vec3(0.7, 0.4, 0.3), vec3(1.5, 1, 0.7)];
	var speeds = [vec3(1), vec3(0.8, 1.1, 0.7), vec3(3.2, 3.8, 2.6), vec3(9, 11, 7)];
	var index = clamp(floor(preset), 0, 3);
	var strength = strengths[index];
	var speed = speeds[index];
	tl_value_set_start(action_camera_cinematic_shake_preset, false);
	tl_value_set(e_value.CAM_FX_SHAKE_MODE, 0, false);
	for (var axis = X; axis <= Z; axis++)
	{
		tl_value_set(e_value.CAM_FX_SHAKE_STRENGTH_X + axis, strength[axis], false);
		tl_value_set(e_value.CAM_FX_SHAKE_SPEED_X + axis, speed[axis], false);
	}
	tl_value_set_done();
}
