/// @desc Adds a shape from the given map (JSON object).
/// @arg map
/// @arg resource
/// CppGen matrix prismabindmat

function model_file_load_shape(map, res)
{
	// Check invisible
	if (!is_undefined(map[?"visible"]) && !map[?"visible"])
		return 0
	
	// Check required fields
	if (!is_string(map[?"type"]))
	{
		log("Missing parameter \"type\"")
		return null
	}
	
	if (!ds_list_valid(map[?"from"]))
	{
		log("Missing array \"from\"")
		return null
	}
	
	if (!ds_list_valid(map[?"to"]))
	{
		log("Missing array \"to\"")
		return null
	}
	
	if (!ds_list_valid(map[?"uv"]))
	{
		log("Missing array \"uv\"")
		return null
	}

	// Validate native polygon and skin data before creating an object or GPU buffer
	var vertices, normals, count, skinbones, skinbind, skinweights;
	vertices = null
	normals = null
	count = 0
	skinbones = []
	skinbind = []
	skinweights = []
	if (map[?"type"] = "motionforge_mesh")
	{
		vertices = map[?"vertices"]
		if (!ds_list_valid(vertices))
			return null
		count = ds_list_size(vertices)
		if (count < 3 || count > 750000 || count mod 3 != 0)
			return null
		for (var i = 0; i < count; i++)
		{
			var vert = vertices[|i];
			if (!ds_list_valid(vert) || ds_list_size(vert) != 5)
				return null
			for (var j = 0; j < 5; j++)
				if (!is_real(vert[|j]) || !(abs(vert[|j]) <= 16000000))
					return null
		}
		if (!is_undefined(map[?"normals"]))
		{
			normals = map[?"normals"]
			if (!ds_list_valid(normals) || ds_list_size(normals) != count)
				return null
			for (var i = 0; i < count; i++)
			{
				var normalrow = normals[|i];
				if (!ds_list_valid(normalrow) || ds_list_size(normalrow) != 3)
					return null
				for (var j = 0; j < 3; j++)
					if (!is_real(normalrow[|j]) || !(abs(normalrow[|j]) <= 1000000))
						return null
			}
		}

		var skin = map[?"skin"];
		if (!is_undefined(skin))
		{
			if (!ds_map_valid(skin))
				return null
			var bones, bind, weights, bonecount;
			bones = skin[?"bones"]
			bind = skin[?"bind_matrices"]
			weights = skin[?"weights"]
			if (!ds_list_valid(bones) || !ds_list_valid(bind) || !ds_list_valid(weights))
				return null
			bonecount = ds_list_size(bones)
			if (bonecount < 1 || bonecount > 4096 || ds_list_size(bind) != bonecount || ds_list_size(weights) != count)
				return null
			for (var i = 0; i < bonecount; i++)
			{
				if (!is_string(bones[|i]) || bones[|i] = "")
					return null
				var bindrow = bind[|i];
				if (!ds_list_valid(bindrow) || ds_list_size(bindrow) != 16)
					return null
				var prismabindmat = MAT_IDENTITY;
				for (var j = 0; j < 16; j++)
				{
					if (!is_real(bindrow[|j]) || !(abs(bindrow[|j]) <= 16000000))
						return null
					prismabindmat[j] = bindrow[|j]
				}
				skinbones[i] = bones[|i]
				skinbind[i] = prismabindmat
			}
			for (var i = 0; i < count; i++)
			{
				var row = weights[|i];
				if (!ds_list_valid(row) || ds_list_size(row) > 8 || ds_list_size(row) mod 2 != 0)
					return null
				skinweights[i] = []
				for (var j = 0; j < ds_list_size(row); j += 2)
				{
					var joint, weight;
					joint = row[|j]
					weight = row[|j+1]
					if (!is_real(joint) || !(joint >= 0 && joint < bonecount) || floor(joint) != joint ||
						!is_real(weight) || !(weight >= 0 && weight <= 1.00001))
						return null
					skinweights[i][j] = joint
					skinweights[i][j+1] = weight
				}
			}
		}
	}
	
	with (new_obj(obj_model_shape))
	{
		// Type
		type = map[?"type"]
		mesh_skin_bones = skinbones
		mesh_skin_bind = skinbind
		mesh_skin_weights = skinweights
		
		// Description (optional)
		description = value_get_string(map[?"description"], "")
		
		// Prisma mesh UVs in all existing converted files were serialized against
		// a padded square. Restore normalized UVs and load their textures unpadded
		// so arbitrary image replacements and normal maps use the full image.
		var normalizeduv = value_get_real(map[?"uv_normalized"], false);
		var prisma_uv = (type = "motionforge_mesh" && (normalizeduv || string_pos("Prisma mesh ", description) = 1));
		var prisma_u_scale = 1;
		var prisma_v_scale = 1;
		
		// Use model blend color
		use_model_color = value_get_real(map[?"use_model_color"], false)
		
		// Texture (optional)
		if (is_string(map[?"texture"]))
		{
			texture_name = map[?"texture"]
			texture_inherit = id
			texture_material_inherit = id
			texture_normal_inherit = id
			
			// Texture size
			if (!ds_list_valid(map[?"texture_size"]))
			{
				log("Missing array \"texture_size\"")
				return null
			}
			
			if (res != null)
			{
				model_file_load_texture(texture_name, res, !prisma_uv)
				
				texture_material_name = value_get_string(map[?"texture_material"], "")
				texture_normal_name = value_get_string(map[?"texture_normal"], "")
				
				if (texture_material_name != "")
					model_file_load_texture_material(texture_material_name, res, !prisma_uv)
				else
					texture_material_inherit = other.texture_material_inherit
				
				if (texture_normal_name != "")
					model_file_load_texture_normal(texture_normal_name, res, !prisma_uv)
				else
					texture_normal_inherit = other.texture_normal_inherit
			}
			else
			{
				texture_material_name = texture_name
				texture_normal_name = texture_name
			}
			
			texture_size = value_get_point2D(map[?"texture_size"])
			var size = max(texture_size[X], texture_size[Y]);
			if (prisma_uv && !normalizeduv && texture_size[X] > 0 && texture_size[Y] > 0)
			{
				prisma_u_scale = size / texture_size[X]
				prisma_v_scale = size / texture_size[Y]
			}
			else if (!prisma_uv)
				texture_size = vec2(size, size) // Legacy model texture convention
			
			texture_scroll_speed = value_get_real(map[?"texture_scroll_speed"], 0)
			texture_scroll_direction = value_get_real(map[?"texture_scroll_direction"], 0)
		}
		else
		{
			// Inherit
			texture_name = ""
			texture_material_name = ""
			texture_normal_name = ""
			texture_inherit = other.texture_inherit
			texture_material_inherit = other.texture_material_inherit
			texture_normal_inherit = other.texture_normal_inherit
			texture_size = texture_inherit.texture_size
			texture_scroll_speed = texture_inherit.texture_scroll_speed
			texture_scroll_direction = texture_inherit.texture_scroll_direction
		}
		
		// Color (optional)
		color_inherit = value_get_real(map[?"color_inherit"], true)
		color_blend = value_get_color(map[?"color_blend"], c_white)
		color_alpha = value_get_real(map[?"color_alpha"], 1)
		
		// Legacy 'brightness' support
		if (is_real(map[?"color_emissive"]))
			color_emissive = value_get_real(map[?"color_emissive"], 0)
		else
			color_emissive = value_get_real(map[?"color_brightness"], 0)
		
		color_mix = value_get_color(map[?"color_mix"], c_black)
		color_mix_percent = value_get_real(map[?"color_mix_percent"], 0)
		
		if (color_inherit)
		{
			color_blend = color_multiply(color_blend, other.color_blend)
			color_alpha *= other.color_alpha
			color_emissive = clamp(color_emissive + other.color_emissive, 0, 1)
			color_mix = color_add(color_mix, other.color_mix)
			color_mix_percent = clamp(color_mix_percent + other.color_mix_percent, 0, 1)
		}
		
		if (color_mix_percent > 0)
			other.part_mixing_shapes = true
		
		// Minecraft color (Only used in states)
		minecraft_color = c_white
		
		// Mirror (optional)
		texture_mirror = value_get_real(map[?"texture_mirror"], false)
		
		// Invert (optional)
		invert = value_get_real(map[?"invert"], false)
		
		// Hide front/back plane faces
		hide_front = value_get_real(map[?"hide_front"], false)
		hide_back = value_get_real(map[?"hide_back"], false)
		
		// Hide backface (old name, for legacy support)
		if (is_bool(map[?"hide_backface"]))
			hide_back = map[?"hide_backface"]
		
		// Face camera (optional, overrides rotation when rendering)
		face_camera = value_get_real(map[?"face_camera"], false)
		
		// Item bounce (optional)
		item_bounce = value_get_real(map[?"item_bounce"], false)
		
		// Move required (optional, amount of position moved from part's timeline to be visible)
		move_required_array = value_get_point3D(map[?"move_required"], vec3(-1, -1, -1))
		if (!array_equals(move_required_array, vec3(-1)))
			move_required = true
		else
			move_required = false
		
		// Floor UVs (Not available for 3D planes, floors UV coords for Bedrock UV support)
		floor_box_uvs = other.floor_box_uvs
		
		// From/To
		from_noscale = value_get_point3D(map[?"from"])
		to_noscale = value_get_point3D(map[?"to"])
		if (type = "plane")
			to_noscale[Y] = from_noscale[Y]
		
		// Inflate (optional)
		inflate = vec3(value_get_real(map[?"inflate"], 0))
		if (type = "plane")
			to_noscale[Y] = from_noscale[Y]
		
		// 3D plane (optional)
		is3d = false
		if (type = "plane")
		{
			is3d = value_get_real(map[?"3d"], false)
			
			// 3D planes expand on Y axis, 2D planes don't
			if (is3d)
			{
				other.has_3d_plane = true
				to_noscale[Y] += 1
			}
			else
				inflate[Y] = 0
		}
		
		// Position (optional)
		position_noscale = value_get_point3D(map[?"position"], point3D(0))
		position = point3D_mul(position_noscale, other.scale)
		
		// Rotation (optional)
		rotation = value_get_point3D(map[?"rotation"], vec3(0, 0, 0))
		
		// Scale (optional)
		scale = value_get_point3D(map[?"scale"], vec3(1, 1, 1))
		scale = vec3_mul(scale, other.scale)
		from = point3D_mul(point3D_sub(from_noscale, inflate), scale)
		to = point3D_mul(point3D_add(to_noscale, inflate), scale)
		
		// Vertex offsets (optional, Modelbench: Community Build compatibility)
		vertex_offsets = array_create(8)
		has_vertex_offsets = false
		for (var i = 0; i < array_length(vertex_offsets); i++)
		{
			var offset = value_get_point3D(map[?"vert" + string(i + 1)], vec3(0))
			vertex_offsets[i] = vec3_mul(offset, scale)
			has_vertex_offsets = has_vertex_offsets || !vec3_equals(offset, vec3(0))
		}

		// Locked shape
		locked = value_get_real(map[?"locked"], false)
		
		// Bending
		bend_shape = value_get_real(map[?"bend"], true)
		bend_part = other.bend_part
		bend_axis = other.bend_axis
		bend_direction_min = other.bend_direction_min
		bend_direction_max = other.bend_direction_max
		bend_default_angle = other.bend_default_angle
		bend_offset = other.bend_offset
		bend_size = other.bend_size
		bend_invert = other.bend_invert
		
		// Create matrix
		matrix = matrix_create(position, vec3(0), vec3(1))
		
		// UV
		uv = value_get_point2D(map[?"uv"])
		
		// Wind
		wind_wave = e_vertex_wave.NONE
		wind_wave_zmin = null
		wind_wave_zmax = null
		
		var windmap = map[?"wind"];
		if (ds_map_valid(windmap))
		{
			if (is_string(windmap[?"axis"]))
			{
				if (windmap[?"axis"] = "y")
					wind_wave = e_vertex_wave.Z_ONLY
				else
					wind_wave = e_vertex_wave.ALL
			}
			
			if (is_real(windmap[?"ymin"]))
				wind_wave_zmin = windmap[?"ymin"]
			
			if (is_real(windmap[?"ymax"]))
				wind_wave_zmax = windmap[?"ymax"]
		}
		
		// Preserve coarse offset faces for the original zero-bend UV interpolation
		if (type = "block")
		{
			vbuffer_default = model_shape_generate_block(vec3(0), !has_vertex_offsets)
			if (other.name = "head" && player_head_vbuffer = null) // Set player head model for world importer
				player_head_vbuffer = vbuffer_default
		}
		else if (type = "plane")
			vbuffer_default = model_shape_generate_plane(vec3(0), !has_vertex_offsets)
		else if (type = "motionforge_mesh")
		{
			bend_shape = false
			has_vertex_offsets = false
			vbuffer_start()
			for (var i = 0; i < count; i += 3)
			{
				if (normals != null)
				{
					for (var corner = 0; corner < 3; corner++)
					{
						var vert, normalrow, nx, ny, nz, normallength;
						vert = vertices[|i+corner]
						normalrow = normals[|i+corner]
						nx = (scale[X] != 0 ? normalrow[|0] / scale[X] : 0)
						ny = (scale[Y] != 0 ? normalrow[|1] / scale[Y] : 0)
						nz = (scale[Z] != 0 ? normalrow[|2] / scale[Z] : 0)
						normallength = point_distance_3d(0, 0, 0, nx, ny, nz)
						if (normallength > 0)
						{
							nx /= normallength
							ny /= normallength
							nz /= normallength
						}
						vertex_add_real(vert[|0]*scale[X], vert[|1]*scale[Y], vert[|2]*scale[Z], nx, ny, nz, vert[|3]*prisma_u_scale, vert[|4]*prisma_v_scale)
					}
					continue
				}
				var a, b, c;
				a = vertices[|i]
				b = vertices[|i+1]
				c = vertices[|i+2]
				vbuffer_add_triangle_real(
					a[|0]*scale[X], a[|1]*scale[Y], a[|2]*scale[Z],
					b[|0]*scale[X], b[|1]*scale[Y], b[|2]*scale[Z],
					c[|0]*scale[X], c[|1]*scale[Y], c[|2]*scale[Z],
					a[|3]*prisma_u_scale, a[|4]*prisma_v_scale, b[|3]*prisma_u_scale, b[|4]*prisma_v_scale, c[|3]*prisma_u_scale, c[|4]*prisma_v_scale)
			}
			vbuffer_default = vbuffer_done()
		}
		else
		{
			vbuffer_default = null
			log("Invalid shape type", type)
			return null
		}
		
		// Update bounds
		var boundsmat, corners;
		boundsmat = matrix_create(position, rotation, vec3(1))
		
		if (type = "plane")
		{
			corners = [
				point3D(from[X], from[Y], from[Z]),
				point3D(to[X], from[Y], from[Z]),
				point3D(from[X], from[Y], to[Z]),
				point3D(to[X], from[Y], to[Z])
			]
			
			if (is3d)
				for (var j = 0; j < 4; j++)
					corners[j + 4] = point3D(corners[j][X], to[Y], corners[j][Z])
		}
		else
		{
			corners = [
				point3D(from[X], to[Y], from[Z]),
				point3D(to[X], to[Y], from[Z]),
				point3D(to[X], from[Y], from[Z]),
				point3D(from[X], from[Y], from[Z]),
				point3D(from[X], to[Y], to[Z]),
				point3D(to[X], to[Y], to[Z]),
				point3D(to[X], from[Y], to[Z]),
				point3D(from[X], from[Y], to[Z])
			]
		}

		bounds_start = point3D_mul_matrix(vec3_add(corners[0], vertex_offsets[0]), boundsmat)
		bounds_end = point3D_copy(bounds_start)
		
		for (var j = 1; j < array_length(corners); j++)
		{
			var corner, offsetindex;
			offsetindex = (type = "plane" ? (j mod 4) : j)
			corner = point3D_mul_matrix(vec3_add(corners[j], vertex_offsets[offsetindex]), boundsmat)
			
			for (var axis = X; axis <= Z; axis++)
			{
				bounds_start[axis] = min(bounds_start[axis], corner[axis])
				bounds_end[axis] = max(bounds_end[axis], corner[axis])
			}
		}

		other.bounds_start[X] = min(other.bounds_start[X], bounds_start[X])
		other.bounds_start[Y] = min(other.bounds_start[Y], bounds_start[Y])
		other.bounds_start[Z] = min(other.bounds_start[Z], bounds_start[Z])
		other.bounds_end[X] = max(other.bounds_end[X], bounds_end[X])
		other.bounds_end[Y] = max(other.bounds_end[Y], bounds_end[Y])
		other.bounds_end[Z] = max(other.bounds_end[Z], bounds_end[Z])
		
		return id
	}
}
