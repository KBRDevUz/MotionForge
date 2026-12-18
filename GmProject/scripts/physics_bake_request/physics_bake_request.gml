/// @desc Prepare world-space colliders without touching the project's keyframes
function physics_bake_request(frames)
{
	var request, metadata, joints, count, dynamiccount;
	request = "{\"fps\":" + string_format(project_tempo, 0, 9) + ",\"frames\":" + string(frames) +
		",\"unitsPerMeter\":" + string_format(block_size, 0, 9) + ",\"gravity\":[0,0," + string_format(-9.81 * block_size, 0, 9) + "],\"ground\":" +
		(env_ground_show ? "true" : "false") + ",\"bodies\":["
	metadata = []
	joints = ""
	count = 0
	dynamiccount = 0

	for (var t = 0; t < ds_list_size(project_timeline_list); t++)
	{
		var tl = project_timeline_list[|t];
		if (tl.physics_settings[0] = 0)
			continue
		if (!physics_timeline_eligible(tl))
			return [ "", [], text_get("physics/root_only") ]
		if (tl.physics_settings[0] = 1 && tl.lock)
			return [ "", [], text_get("physics/locked") ]
		if (tl.physics_link_missing)
			return [ "", [], text_get("physics/missing_link") ]

		with (tl)
		{
			var bounds, center, halfsize, offset, pose, settings, collider, radius, shapes;
			settings = physics_settings
			shapes = [ "box", "sphere", "cylinder", "cone", "torus" ]
			bounds = tl_get_bounds(true)
			if (bounds = null)
				return [ "", [], text_get("physics/no_bounds") ]
			center = point3D_mul(point3D_add(bounds[0], bounds[1]), 0.5)
			halfsize = point3D_mul(point3D_sub(bounds[1], bounds[0]), 0.5)
			for (var a = X; a <= Z; a++)
				halfsize[@a] = max(block_size * 0.05, halfsize[a])
			collider = settings[1]
			if (collider = 5)
			{
				collider = 0
				if (type = e_tl_type.SPHERE)
					collider = 1
				else if (type = e_tl_type.CYLINDER)
					collider = 2
				else if (type = e_tl_type.CONE)
					collider = 3
			}
			// Curved colliders are upright. Arbitrary rotated/elliptical meshes
			// are intentionally represented by explicitly chosen bounds proxies.
			radius = collider = 1 ? max(halfsize[X], halfsize[Y], halfsize[Z]) : min(halfsize[X], halfsize[Y])
			pose = physics_pose_values()
			offset = point3D_sub(point3D(pose[0], pose[1], pose[2]), center)
			array_add(metadata, [ id, offset, pose ])

			if (count > 0)
				request += ","
			request += "{\"id\":\"" + json_string_encode(save_id) + "\",\"dynamic\":" +
				(settings[0] = 1 ? "true" : "false") + ",\"shape\":\"" +
				shapes[collider] + "\",\"position\":" + physics_json_vec(center) +
				",\"halfExtents\":" + physics_json_vec(halfsize) +
				",\"radius\":" + string_format(radius, 0, 9) +
				",\"velocity\":" + physics_json_vec(point3D(settings[6], settings[7], settings[8])) +
				",\"launchFrame\":" + string(min(settings[11], frames)) + ",\"mass\":" + string_format(settings[2], 0, 9) +
				",\"restitution\":" + string_format(settings[3], 0, 9) +
				",\"friction\":" + string_format(settings[4], 0, 9) +
				",\"damping\":" + string_format(settings[5], 0, 9) +
				",\"gravityScale\":" + string_format(settings[9], 0, 9) + ",\"wind\":" + physics_json_vec(point3D(settings[15], settings[16], settings[17])) + "}"
			if (physics_link != "")
			{
				if (joints != "")
					joints += ","
				joints += "{\"first\":\"" + json_string_encode(physics_link) +
					"\",\"second\":\"" + json_string_encode(save_id) + "\",\"stiffness\":" + string_format(settings[12], 0, 9) +
                    ",\"damping\":" + string_format(settings[13], 0, 9) + ",\"collideConnected\":" + (settings[14] ? "true" : "false") + "}"
			}
			dynamiccount += settings[0] = 1 ? 1 : 0
			count++
		}
	}

	if (dynamiccount = 0)
		return [ "", [], text_get("physics/no_dynamic") ]
	if (count > 128 || dynamiccount * (frames + 1) > 4096)
		return [ "", [], text_get("physics/bake_limit") ]
	return [ request + "],\"joints\":[" + joints + "]}", metadata, "" ]
}


