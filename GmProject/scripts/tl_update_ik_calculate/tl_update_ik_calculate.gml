/// @desc Calculates FABRIK for the leaf bone and parent bones.

function tl_update_ik_calculate()
{
    // Evaluated keys may reference a deleted target after Undo, or a corrupt
    // imported/self reference. Clear only the evaluated value; keep key data
    // intact so Undo/Redo can restore the original target.
    if (value[e_value.IK_TARGET] != null &&
        !ik_target_independent(id, value[e_value.IK_TARGET]))
        value[e_value.IK_TARGET] = null
    if (value[e_value.IK_TARGET_ANGLE] != null &&
        !ik_target_independent(id, value[e_value.IK_TARGET_ANGLE]))
        value[e_value.IK_TARGET_ANGLE] = null

	// Targetless joint data is only consumed by the selected-part bone display
	if ((value[e_value.IK_TARGET] = null || value[e_value.IK_BLEND] <= 0) && !(debug_show_bones && selected))
	{
		var hadtarget = ik_target_prev != null;
		if (hadtarget || array_length(part_joints_matrix) > 0 || array_length(part_joints_pos) > 0 || array_length(part_joints_bone_matrix) > 0)
		{
			part_joints_pos = []
			part_joints_matrix = []
			part_joints_bone_matrix = []
			part_joint_bend_angle = 0
			ik_target_prev = null
			ik_target_angle_prev = null
			ik_target_pos = [ 0, 0, 0 ]
			ik_target_angle_pos = [ 0, 0, 0 ]
			ik_matrix_prev = null
			ik_blend_prev = value[e_value.IK_BLEND]
			ik_angle_offset_prev = value[e_value.IK_ANGLE_OFFSET]
		}
		
		if (hadtarget)
			update_matrix = true
		
		return 0
	}

	var jointpos, jointlength, bend, bendmat, offset, offsetpos, nobend, endpos, haspole, polepos, mat;
	jointpos = []
	jointlength = []
	offset = model_part.bend_end_offset
	offsetpos = [ 0, 0, 0 ]
	nobend = true
	endpos = [ 0, 0, 0 ]
	mat = matrix_parent_pre_ik

    // A zero/singular scale cannot produce an inverse orientation.
    var det = mat[0] * (mat[5] * mat[10] - mat[9] * mat[6]) -
        mat[4] * (mat[1] * mat[10] - mat[9] * mat[2]) +
        mat[8] * (mat[1] * mat[6] - mat[5] * mat[2]);
    if (!(abs(det) > 0.000000000001) || !(abs(det) < 1000000000000))
    {
        if (array_length(part_joints_matrix) > 0)
        {
            part_joints_matrix = []
            part_joints_pos = []
            part_joints_bone_matrix = []
            update_matrix = true
        }
        ik_target_prev = null
        return 0
    }
	
	// Do we need to update?
	var targetupdate, poleupdate, matupdate, blendupdate;
	targetupdate = false
	poleupdate = false
	matupdate = (array_length(part_joints_pos) = 0)
	blendupdate = false
	
	if (value[e_value.IK_TARGET] != null && ik_target_pos != null)
		targetupdate = !array_equals(ik_target_pos, value[e_value.IK_TARGET].world_pos)
	
	targetupdate = (targetupdate || (ik_target_prev != value[e_value.IK_TARGET]))
	ik_target_prev = value[e_value.IK_TARGET]
	
	if (value[e_value.IK_TARGET_ANGLE] != null)
		if (ik_target_angle_pos != null)
			poleupdate = !array_equals(ik_target_angle_pos, value[e_value.IK_TARGET_ANGLE].world_pos)
	
	poleupdate = (poleupdate || (ik_target_angle_prev != value[e_value.IK_TARGET_ANGLE]))
	ik_target_angle_prev = value[e_value.IK_TARGET_ANGLE]
	
	if (ik_matrix_prev != null)
		matupdate = (matupdate || !array_equals(ik_matrix_prev, matrix))
	
	blendupdate = (ik_blend_prev != value[e_value.IK_BLEND])
	ik_blend_prev = value[e_value.IK_BLEND]
	
	if (!blendupdate && !targetupdate && !poleupdate && !matupdate && (value[e_value.IK_ANGLE_OFFSET] = ik_angle_offset_prev))
		return 0
	
	ik_angle_offset_prev = value[e_value.IK_ANGLE_OFFSET]
	ik_matrix_prev = matrix
	
	// Offset pole target to ensure correct angle math
	haspole = (value[e_value.IK_TARGET_ANGLE] != null && value[e_value.IK_TARGET] != null)
	if (haspole)
	{
		polepos = array_copy_1d(value[e_value.IK_TARGET_ANGLE].world_pos)
		
		ik_target_angle_pos = array_copy_1d(polepos)
		
		if (polepos[X] = world_pos[X])
			polepos[X] += 0.0001
		
		if (polepos[Y] = world_pos[Y])
			polepos[Y] += 0.0001
		
		if (polepos[Z] = world_pos[Z])
			polepos[Z] += 0.0001
		
		endpos = value[e_value.IK_TARGET].world_pos
		
		if (polepos[X] = endpos[X])
			polepos[X] += 0.0001
		
		if (polepos[Y] = endpos[Y])
			polepos[Y] += 0.0001
		
		if (polepos[Z] = endpos[Z])
			polepos[Z] += 0.0001
	}
	
	// Calculate joint positions from body part
	bend = vec3(0)//value[e_value.BEND_ANGLE_X], value[e_value.BEND_ANGLE_Y], value[e_value.BEND_ANGLE_Z])
	
	// Origin
	jointpos[0] = matrix_position(mat)
	
	// Middle joint
	bendmat = matrix_multiply(model_part_get_bend_matrix(model_part, bend, point3D(0)), mat)
	jointpos[1] = matrix_position(bendmat)
	
	// End effector
	switch (model_part.bend_part)
	{
		case e_part.UPPER:	offsetpos = [ 0, 0, offset ]; break
		case e_part.LOWER:	offsetpos = [ 0, 0, -offset ]; break
		case e_part.RIGHT:	offsetpos = [ offset, 0, 0 ]; break
		case e_part.LEFT:	offsetpos = [ -offset, 0, 0 ]; break
		case e_part.FRONT:	offsetpos = [ 0, offset, 0 ]; break
		case e_part.BACK:	offsetpos = [ 0, -offset, 0 ]; break
	}
	
	bendmat = matrix_multiply(matrix_create(offsetpos, vec3(0), vec3(1)), matrix_multiply(model_part_get_bend_matrix(model_part, bend, point3D(0)), mat))
	jointpos[2] = matrix_position(bendmat)
	
	// Only calculate IK if target is set
	if (value[e_value.IK_TARGET] != null)
	{
		endpos = array_copy_1d(value[e_value.IK_TARGET].world_pos)
		// Cache the actual target, not the blend-dependent solver position
		ik_target_pos = array_copy_1d(endpos)
		
        // Solve at full IK weight. Blend the resulting rotation and bend
        // angle, not the endpoint *and* angle: that double-weighted the elbow.
		
		//endpos = point3D_mul_matrix(endpos, mat)
		
		// Calculate lengths of bones between joints
		jointlength[0] = point3D_distance(jointpos[0], jointpos[1])
		jointlength[1] = point3D_distance(jointpos[1], jointpos[2])
		jointlength[2] = 0
		
		// Check for inverted part
		if (!model_part.bend_invert[X])
		{
			jointpos[1] = point3D_add(jointpos[0], vec3_mul(point3D_sub(jointpos[0], jointpos[1]), 1))
			jointpos[2] = point3D_add(jointpos[0], vec3_mul(point3D_sub(jointpos[0], jointpos[2]), 1))
		}
		
		// Analytic two-link solution. Clamp to the reachable annulus and keep
		// the target unchanged. A straight limb no longer needs an artificial
		// target displacement (which failed for X-aligned chains).
		var ika, ikb, ikd, ikaxis, ikalong, ikheight, ikbend, ikseed;
		ika = jointlength[0]
		ikb = jointlength[1]
		ikd = point3D_distance(jointpos[0], endpos)
		if (ikd > 0.000001)
			ikaxis = vec3_direction(jointpos[0], endpos)
		else
			ikaxis = vec3_direction(jointpos[0], jointpos[1])

		// A tiny positive radius avoids a zero-length pole/orientation axis.
		ikd = clamp(ikd, max(abs(ika - ikb), min(0.000001, ika + ikb)), ika + ikb)
		if (ika > 0.000001 && ikb > 0.000001 && ikd > 0)
		{
			ikalong = clamp((ika * ika - ikb * ikb + ikd * ikd) / (2 * ikd), -ika, ika)
			ikheight = sqrt(max(0, (ika - ikalong) * (ika + ikalong)))
			ikbend = point3D_sub(jointpos[1], jointpos[0])
			ikbend = point3D_sub(ikbend, vec3_mul(ikaxis, vec3_dot(ikbend, ikaxis)))
			if (point3D_distance(vec3(0), ikbend) < 0.000001)
			{
				if (abs(ikaxis[X]) < 0.8)
					ikseed = vec3(1, 0, 0)
				else
					ikseed = vec3(0, 1, 0)
				ikbend = point3D_sub(ikseed, vec3_mul(ikaxis, vec3_dot(ikseed, ikaxis)))
			}
			jointpos[1] = point3D_add(jointpos[0], point3D_add(vec3_mul(ikaxis, ikalong), vec3_mul(vec3_normalize(ikbend), ikheight)))
			jointpos[2] = point3D_add(jointpos[0], vec3_mul(ikaxis, ikd))
			nobend = ikheight < 0.000001
		}
	}
	
	// Get positions/directions
	var p0, p1, p2, p0proj, p1proj, p2proj, ab, bc, ac, n;
	p0 = jointpos[0]
	p1 = jointpos[1]
	p2 = jointpos[2]
	
	if (value[e_value.IK_TARGET] != null)
	{
		var matinv = matrix_inverse_ext(mat);
		p0 = point3D_mul_matrix(jointpos[0], matinv)
		p1 = point3D_mul_matrix(jointpos[1], matinv)
		p2 = point3D_mul_matrix(jointpos[2], matinv)
		
		if (haspole)
			polepos = point3D_mul_matrix(polepos, matinv)
	}
	
	ab = vec3_direction(p0, p1)
	bc = vec3_direction(p1, p2)
	ac = vec3_direction(p0, p2)
	
	// Apply pole target rotation to second joint (if bending)
	if (haspole && !nobend)
	{
		var poleproj, angle;
		poleproj = point3D_project_plane(polepos, p0, ac)
		p1proj = point3D_project_plane(p1, p0, ac)
		if (point3D_distance(poleproj,p0) > 0.000001 && point3D_distance(p1proj,p0) > 0.000001)
            angle = point3D_angle_signed(point3D_sub(p1proj, p0), point3D_sub(poleproj, p0), ac)
        else
            angle = 0
		
		p1 = point3D_add(p0, vec3_rotate_axis_angle(point3D_sub(p1, p0), ac, degtorad(angle + value[e_value.IK_ANGLE_OFFSET])))
		
		// Update directions
		ab = vec3_direction(p0, p1)
		bc = vec3_direction(p1, p2)
	}
	
	// Get front-facing direction
	if (!haspole && nobend)
	{
		// No pole target and straight, use arbitrary direction
		if (ab[X] = 0 && ab[Y] = 0)
			n = vec3_normal(ab, -90)
		else
			n = vec3_normal(ab, 0)
	}
	else
	{
		if (haspole && nobend) // Uses pole target & no bending present
			p2proj = point3D_project_plane(polepos, p0, ab)
		else
			p2proj = point3D_project_plane(p2, p0, ab)
		
		if (point3D_distance(p2proj,p0) <= 0.000001)
            n = vec3_normal(ab, abs(ab[Z]) > .9 ? -90 : 0)
        else
            n = vec3_direction(p2proj, p0)
		
		// Apply angle offset to no-bend
		if (haspole && nobend)
			n = vec3_rotate_axis_angle(n, ac, degtorad(value[e_value.IK_ANGLE_OFFSET]))
		
		// Flip direction based on invert
		if (model_part.bend_invert[X])
			n = vec3_mul(n, -1)
		
		if (haspole && nobend)
			n = vec3_mul(n, -1)
	}
	
	// First joint
	part_joints_pos[0] = p0
	part_joints_matrix[0] = rig_blend_rotation(matrix_create_rotate_to(n, vec3_mul(ab, -1)), value[e_value.IK_BLEND])
	part_joints_bone_matrix[0] = matrix_create_rotate_to(n, ab)
	
	// Second joint
	if (!nobend)
	{
		p0proj = point3D_project_plane(p0, p1, bc)
		n = vec3_direction(p1, p0proj)
	}
	
	part_joints_pos[1] = p1
	part_joints_matrix[1] = matrix_create_rotate_to(n, vec3_mul(bc, -1))
	part_joints_bone_matrix[1] = matrix_create_rotate_to(n, bc)
	
	// Third joint (Not *needed*, but just in case...)
	part_joints_pos[2] = p2
	part_joints_matrix[2] = part_joints_matrix[1]
	part_joints_bone_matrix[2] = part_joints_bone_matrix[1]
	
	// Bend angle
	part_joint_bend_angle = clamp(radtodeg(arccos(clamp(vec3_dot(ab, bc), -1, 1))), model_part.bend_direction_min[X], model_part.bend_direction_max[X])
	
	// Update matrix
	if (value[e_value.IK_TARGET] != null || targetupdate)
		update_matrix = true
	
	return 0
}



// Reject feedback from the joint's own hierarchy, including malformed parent
// loops. Null is the explicit "no target" value and always permitted.
function ik_target_independent(source, target)
{
    if (target == null)
        return true
    if (target == app)
        return false
    var cursor = target;
    for (var depth = 0; depth < 1024; depth++)
    {
        if (cursor == app)
            return true
        if (cursor == source || cursor == null || !instance_exists(cursor))
            return false
        cursor = cursor.parent
    }
    return false
}

function ik_selection_target_valid(target)
{
    if (target == null)
        return true
    for (var i = 0; i < ds_list_size(project_timeline_list); i++)
    {
        var joint = project_timeline_list[|i];
        if (joint.selected && !ik_target_independent(joint, target))
            return false
    }
    return true
}


// Blend an orthonormal correction from identity along the shortest rotation.
// Extract a quaternion using the largest diagonal near 180 degrees; avoid
// interpolating matrix entries, which introduces scale and shear.
function rig_blend_rotation(mat,amount)
{
    if (amount <= 0) return matrix_copy(MAT_IDENTITY)
    if (amount >= 1) return matrix_copy(mat)
    var trace = mat[0]+mat[5]+mat[10];
    var qw, qx, qy, qz, scale;
    if (trace > 0)
    {
        scale = 2*sqrt(max(0,1+trace))
        if (scale <= .000001) return matrix_copy(MAT_IDENTITY)
        qw = scale*.25
        qx = (mat[6]-mat[9])/scale
        qy = (mat[8]-mat[2])/scale
        qz = (mat[1]-mat[4])/scale
    }
    else if (mat[0] >= mat[5] && mat[0] >= mat[10])
    {
        scale = 2*sqrt(max(0,1+mat[0]-mat[5]-mat[10]))
        if (scale <= .000001) return matrix_copy(MAT_IDENTITY)
        qw = (mat[6]-mat[9])/scale
        qx = scale*.25
        qy = (mat[1]+mat[4])/scale
        qz = (mat[2]+mat[8])/scale
    }
    else if (mat[5] >= mat[10])
    {
        scale = 2*sqrt(max(0,1+mat[5]-mat[0]-mat[10]))
        if (scale <= .000001) return matrix_copy(MAT_IDENTITY)
        qw = (mat[8]-mat[2])/scale
        qx = (mat[1]+mat[4])/scale
        qy = scale*.25
        qz = (mat[6]+mat[9])/scale
    }
    else
    {
        scale = 2*sqrt(max(0,1+mat[10]-mat[0]-mat[5]))
        if (scale <= .000001) return matrix_copy(MAT_IDENTITY)
        qw = (mat[1]-mat[4])/scale
        qx = (mat[2]+mat[8])/scale
        qy = (mat[6]+mat[9])/scale
        qz = scale*.25
    }
    var length = sqrt(qw*qw+qx*qx+qy*qy+qz*qz);
    if (!(length > .000001) || !(length < 1000))
        return matrix_copy(MAT_IDENTITY)
    if (qw < 0)
    {
        qw = -qw
        qx = -qx
        qy = -qy
        qz = -qz
    }
    var axis = vec3(qx,qy,qz);
    var axislength = sqrt(qx*qx+qy*qy+qz*qz);
    if (axislength <= .000001)
        return matrix_copy(MAT_IDENTITY)
    axis = vec3_mul(axis,1/axislength)
    var angle = 2*arccos(clamp(qw/length,-1,1))*amount;
    return matrix_copy(matrix_create_axis_angle(axis,cos(angle)))
}
