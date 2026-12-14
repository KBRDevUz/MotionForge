/// @desc Updates imported skin meshes after all joint timelines have been evaluated
/// CppGen matrix shapemat
/// CppGen matrix inversemesh
/// CppGen matrix skinmat
/// CppGen matrix previous

function tl_update_model_skin()
{
	if (!is_cpp() || model_part = null || part_of = null || model_part.shape_list = null || part_of.part_list = null)
		return false

	var partcount, refreshbones, changed;
	partcount = ds_list_size(part_of.part_list)
	refreshbones = (model_skin_root != part_of || model_skin_part_count != partcount)
	changed = false
	if (refreshbones)
	{
		model_skin_bones = []
		model_skin_pose = []
		model_skin_root = part_of
		model_skin_part_count = partcount
	}

	for (var s = 0; s < ds_list_size(model_part.shape_list); s++)
	{
		var shape, bonecount;
		shape = model_part.shape_list[|s]
		if (shape.type != "motionforge_mesh")
			continue
		bonecount = array_length(shape.mesh_skin_bones)
		if (bonecount = 0)
			continue

		if (s >= array_length(model_skin_bones))
			model_skin_bones[s] = []
		if (s >= array_length(model_skin_pose))
			model_skin_pose[s] = []

		var shapemat, inversemesh, determinant;
		shapemat = matrix_multiply(shape.matrix, matrix_render)
		determinant = shapemat[0] * (shapemat[5] * shapemat[10] - shapemat[9] * shapemat[6]) -
			shapemat[4] * (shapemat[1] * shapemat[10] - shapemat[9] * shapemat[2]) +
			shapemat[8] * (shapemat[1] * shapemat[6] - shapemat[5] * shapemat[2])
		// A zero-scale mesh has no inverse and is evaluated again when its scale recovers
		if (!(abs(determinant) > 0))
			continue
		inversemesh = matrix_inverse_ext(shapemat)

		var pose, posechanged;
		pose = []
		posechanged = (array_length(model_skin_pose[s]) != bonecount)
		for (var b = 0; b < bonecount; b++)
		{
			var bone;
			bone = null
			if (b < array_length(model_skin_bones[s]))
				bone = model_skin_bones[s][b]
			if (!instance_exists(bone) || bone.model_part_name != shape.mesh_skin_bones[b])
			{
				bone = null
				for (var p = 0; p < partcount; p++)
				{
					var candidate = part_of.part_list[|p];
					if (instance_exists(candidate) && candidate.model_part_name = shape.mesh_skin_bones[b])
					{
						bone = candidate
						break
					}
				}
				model_skin_bones[s][b] = bone
			}

			var skinmat = MAT_IDENTITY;
			if (bone != null)
			{
				// matrix_multiply(a,b) applies a before b in the engine convention
				skinmat = matrix_multiply(matrix_multiply(shape.mesh_skin_bind[b], bone.matrix), inversemesh)
			}
			pose[b] = skinmat
			if (!posechanged)
			{
				var previous = model_skin_pose[s][b];
				for (var j = 0; j < 16; j++)
					if (abs(skinmat[j] - previous[j]) > 0.00000001)
						posechanged = true
			}
		}

		if (model_shape_vbuffer_map = null)
			model_shape_vbuffer_map = ds_int_map_create()
		var vbuf = model_shape_vbuffer_map[?shape];
		if (is_undefined(vbuf) || vbuf = null || vbuf = shape.vbuffer_default)
		{
			vbuf = null
			posechanged = true
		}
		if (!posechanged)
			continue

		var result = motionforge_mesh_skin(vbuf, shape.vbuffer_default, shape.mesh_skin_weights, pose);
		if (result < 0)
			continue
		model_shape_vbuffer_map[?shape] = result
		model_skin_pose[s] = pose
		model_part_shape_data_update = true
		changed = true
	}

	if (changed)
		tl_update_model_shape_render(true)
	return changed
}
