/// @desc Build a camera projection with an optional horizontal capture squeeze
function camera_cinematic_projection(fov, aspect, znear, zfar, squeeze = 1)
{
	var projection = matrix_build_projection_perspective_fov(-fov, -aspect, znear, zfar);
	projection[0] /= clamp(squeeze, 0.25, 4);
	return projection;
}

/// @desc Sample the same seeded shake for preview, export and the camera outline
function camera_cinematic_shake(values, frame, tempo)
{
	var seed = floor(clamp(values[e_value.CAM_FX_SHAKE_SEED], 0, 1000000));
	var time = frame / max(0.0001, tempo);
	var phase = seed * 17.137;
	return vec3(
		simplex1d_lib(time * values[e_value.CAM_FX_SHAKE_SPEED_X] + phase) * values[e_value.CAM_FX_SHAKE_STRENGTH_X],
		simplex2d_lib(time * values[e_value.CAM_FX_SHAKE_SPEED_Y] + phase, 1000 + seed * 0.173) * values[e_value.CAM_FX_SHAKE_STRENGTH_Y],
		simplex2d_lib(time * values[e_value.CAM_FX_SHAKE_SPEED_Z] + phase, 2000 + seed * 0.317) * values[e_value.CAM_FX_SHAKE_STRENGTH_Z]
	);
}

/// @desc Blend an angle on the shortest arc without a discontinuity at 360 degrees
function camera_cinematic_angle(from, to, blend)
{
	var delta = to - from;
	delta -= floor((delta + 180) / 360) * 360;
	return from + delta * clamp(blend, 0, 1);
}

/// @desc Aim a camera while retaining translation, scale and a safe vertical heading
function camera_cinematic_aim(base, target, offset, blend)
{
	var result = matrix_copy(base);
	var position = matrix_position(base);
	var difference = vec3_sub(target, position);
	if (vec3_dot(difference, difference) < 0.000000000001 || blend <= 0)
		return result;

	var rotation = matrix_copy(base);
	matrix_remove_scale(rotation);
	var current = matrix_rotation_global(rotation);
	var desired = point_direction_3d(position, target);
	if (sqr(difference[X]) + sqr(difference[Y]) < 0.000000000001)
		desired[Z] = current[Z];
	desired = vec3_add(desired, offset);

	for (var axis = X; axis <= Z; axis++)
		desired[axis] = camera_cinematic_angle(current[axis], desired[axis], blend);
	matrix_remove_rotation(result);
	return matrix_multiply(matrix_create(vec3(0), desired, vec3(1)), result);
}

/// @desc Resolve tracking after all targets have their final position for this frame
function camera_cinematic_matrix(tl)
{
	var target = tl.value[e_value.LOOK_AT_TARGET];
	if (target == null || target == tl || !instance_exists(target))
		return matrix_copy(tl.matrix);
	return camera_cinematic_aim(tl.cinematic_aim_base, matrix_position(target.matrix),
		vec3(tl.value[e_value.LOOK_AT_OFFSET_X], tl.value[e_value.LOOK_AT_OFFSET_Y], tl.value[e_value.LOOK_AT_OFFSET_Z]),
		tl.value[e_value.LOOK_AT_BLEND]);
}

/// @desc Sample a smooth camera move in its parent coordinate space
function camera_cinematic_move(position, rotation, preset, distance, progress)
{
	var amount = clamp(progress, 0, 1);
	amount = amount * amount * (3 - 2 * amount);
	var basis = matrix_create(position, rotation, vec3(1));
	var forward = vec3_sub(point3D_mul_matrix(vec3(0, 1, 0), basis), position);
	var right = vec3_sub(point3D_mul_matrix(vec3(1, 0, 0), basis), position);
	var up = vec3_sub(point3D_mul_matrix(vec3(0, 0, 1), basis), position);
	var result = point3D_copy(position);
	var angles = point3D_copy(rotation);
	if (preset == 0 || preset == 1)
		result = vec3_add(position, vec3_mul(forward, distance * amount * (preset == 0 ? 1 : -1)));
	else if (preset == 2 || preset == 3)
		result = vec3_add(position, vec3_mul(right, distance * amount * (preset == 2 ? -1 : 1)));
	else if (preset == 4)
		result = vec3_add(position, vec3_mul(up, distance * amount));
	else if (preset == 5 || preset == 6)
	{
		// The center lies ahead of the initial camera, preserving the first pose
		var center = vec3_add(position, vec3_mul(forward, distance));
		var delta = vec3_sub(position, center);
		var angle = 90 * amount * (preset == 5 ? -1 : 1);
		result = vec3_add(center, vec3(delta[X] * dcos(angle) - delta[Y] * dsin(angle), delta[X] * dsin(angle) + delta[Y] * dcos(angle), delta[Z]));
		// Native positive camera yaw turns from +Y toward +X
		angles[Z] -= angle;
	}
	return [result, angles];
}
