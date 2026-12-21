/// @desc Updates imported skin meshes after all joint timelines have been evaluated
/// CppGen matrix prismashapemat
/// CppGen matrix prismainversemesh
/// CppGen matrix prismaskinmat
/// CppGen matrix prismapreviouspose

function tl_update_model_skin(livepass = false)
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
		model_skin_override_cache = []
		model_skin_override_invalid = []
		model_skin_root = part_of
		model_skin_part_count = partcount
	}

	for (var s = 0; s < ds_list_size(model_part.shape_list); s++)
	{
		var shape, bonecount;
		shape = model_part.shape_list[|s]
        var live = mesh_motion_is_live(model_mesh_motion_payload) && s = model_mesh_motion_slot;
        if (model_mesh_motion_active && s = model_mesh_motion_slot && !(live && livepass))
            continue
		if (shape.type != "motionforge_mesh")
			continue
		bonecount = array_length(shape.mesh_skin_bones)
		if (bonecount = 0)
			continue

		if (s >= array_length(model_skin_bones))
			model_skin_bones[s] = []
		if (s >= array_length(model_skin_pose))
			model_skin_pose[s] = []

		var prismashapemat, prismainversemesh, determinant;
		prismashapemat = matrix_multiply(shape.matrix, matrix_render)
		determinant = prismashapemat[0] * (prismashapemat[5] * prismashapemat[10] - prismashapemat[9] * prismashapemat[6]) -
			prismashapemat[4] * (prismashapemat[1] * prismashapemat[10] - prismashapemat[9] * prismashapemat[2]) +
			prismashapemat[8] * (prismashapemat[1] * prismashapemat[6] - prismashapemat[5] * prismashapemat[2])
		// A zero-scale mesh has no inverse and is evaluated again when its scale recovers
		if (!(abs(determinant) > 0))
			continue
		prismainversemesh = matrix_inverse_ext(prismashapemat)

		var pose, posechanged, allbones;
		allbones = true
		pose = []
		posechanged = (array_length(model_skin_pose[s]) != bonecount) || (live && livepass && model_mesh_motion_active)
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
                        if (!bone.prisma_bone && bone.prisma_material_inherit_v2)
                        {
                            bone.prisma_bone = true
                            bone.keyframe_value_cache_valid = false
                        }
						break
					}
				}
				model_skin_bones[s][b] = bone
			}

			var prismaskinmat = MAT_IDENTITY;
			if (bone != null)
			{
				// matrix_multiply(a,b) applies a before b in the engine convention
				prismaskinmat = matrix_multiply(matrix_multiply(shape.mesh_skin_bind[b], bone.matrix), prismainversemesh)
			}
			else
				allbones = false
			pose[b] = prismaskinmat
			if (!posechanged)
			{
				var prismapreviouspose = model_skin_pose[s][b];
				for (var j = 0; j < 16; j++)
					if (abs(prismaskinmat[j] - prismapreviouspose[j]) > 0.00000001)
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
        // Missing joints must not silently distort a partially bound mesh.
        // Restore the source geometry until all referenced joints resolve.
        if (!allbones)
        {
            if (vbuf != null)
            {
                vbuffer_destroy(vbuf)
                model_shape_vbuffer_map[?shape] = shape.vbuffer_default
                model_part_shape_data_update = true
                changed = true
            }
            model_skin_pose[s] = []
            continue
        }
		if (!posechanged)
			continue

        // Source fingerprint is checked once per geometry/override invalidation.
        // All render passes consume the same per-instance skinned buffer.
        var activeweights = shape.mesh_skin_weights;
        if (s >= array_length(model_skin_override_cache) || !is_array(model_skin_override_cache[s]))
        {
            model_skin_override_cache[s] = []
            model_skin_override_invalid[s] = false
            var payload = weight_paint_find_override(id,s);
            if (payload != "")
            {
                var decoded = motionforge_weight_decode(shape.vbuffer_default,weight_paint_bone_names(shape),shape.mesh_skin_bind,shape.mesh_skin_weights,payload);
                if (array_length(decoded) = array_length(shape.mesh_skin_weights))
                    model_skin_override_cache[s] = decoded
                else
                    model_skin_override_invalid[s] = true
            }
        }
        if (array_length(model_skin_override_cache[s]) > 0)
            activeweights = model_skin_override_cache[s]
        var result = motionforge_mesh_skin(vbuf, shape.vbuffer_default, activeweights, pose);
		if (result < 0)
        {
            if (live && livepass)
            {
                if (vbuf != null)
                {
                    vbuffer_destroy(vbuf)
                    model_shape_vbuffer_map[?shape] = shape.vbuffer_default
                    model_part_shape_data_update = true
                    changed = true
                }
                model_skin_pose[s] = []
            }
			continue
        }
		model_shape_vbuffer_map[?shape] = result
		model_skin_pose[s] = pose
		model_part_shape_data_update = true
		changed = true
	}

	if (changed)
		tl_update_model_shape_render(true)
	return changed
}

