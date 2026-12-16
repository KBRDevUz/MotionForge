/// @desc Bounded precipitation, plane impacts and world-space lightning at timeline time

function render_weather()
{
	// Only precipitation layers generate geometry; atmosphere-only layers do not.
	if (!render_weather_enabled || !render_background)
		return 0
	if ((!weather_has_precipitation(env_weather) || env_weather_intensity <= 0) && (!env_ground_show || weather_ground_wetness() <= 0.02))
	{
		weather_render_free()
		if (render_weather_vbuffer != null)
			vbuffer_destroy(render_weather_vbuffer)
		render_weather_vbuffer = null
		render_weather_key = ""
		return 0
	}

	// Weather does not contribute to picking or shadow-map caches
	if (render_mode = e_render_mode.CLICK || render_mode = e_render_mode.SELECT ||
		render_mode = e_render_mode.PLACE_SELECT || render_mode = e_render_mode.PLACE_PARENT ||
		render_mode = e_render_mode.HIGH_LIGHT_SUN_DEPTH || render_mode = e_render_mode.HIGH_LIGHT_POINT_DEPTH ||
		render_mode = e_render_mode.HIGH_LIGHT_SPOT_DEPTH)
		return 0

	var rain, hail, drizzle, blizzard, cell, cx, cy, cz, seconds, windx, windy, windtime, gustspeed, gust, speed, count, amount, ground, groundcell, flash, key;
	var modes, mode, layers, modeindex;
	modes = string_split_escaped(env_weather, "+")
	layers = 0
	for (var mi = 0; mi < array_length(modes); mi++)
	{
		if (weather_has_precipitation(modes[mi]))
			layers++
	}
	cell = block_size * 4
	cx = floor(cam_from[X] / cell)
	cy = floor(cam_from[Y] / cell)
	cz = floor(cam_from[Z] / cell)
	seconds = weather_seconds()
	gustspeed = weather_number(env_wind_directional_speed, 0.2, 0, 10)
	windx = (env_wind && setting_wind_enable) ? lengthdir_x(block_size * weather_number(env_wind_directional_strength, 1.5, 0, 100), env_wind_direction) : 0
	windy = (env_wind && setting_wind_enable) ? lengthdir_y(block_size * weather_number(env_wind_directional_strength, 1.5, 0, 100), env_wind_direction) : 0
	ground = weather_ground_height()
	groundcell = floor(ground / cell)
	flash = weather_lightning_at_frame()
	key = env_weather + "|" + string(env_weather_density) + "|" + string(env_weather_intensity) + "|" +
		string(cx) + "|" + string(cy) + "|" + string(cz) + "|" + string(timeline_marker) + "|" + string(project_tempo) + "|" +
		string(windx) + "|" + string(windy) + "|" + string(env_weather_gust) + "|" + string(gustspeed) + "|" + string(env_weather_seed) + "|" +
		string(env_ground_show) + "|" + string(ground) + "|" + string(weather_ground_wetness()) + "|" + string(weather_ground_ice()) + "|" + string(app.env_weather_climate[3]) + "|" + string(env_weather_lightning_interval) + "|" + string(flash)

	submit_batch()
	if (render_weather_key != key)
	{
		if (render_weather_vbuffer != null)
			vbuffer_destroy(render_weather_vbuffer)
		render_weather_vbuffer = null
		weather_render_clear_frame()
		// Bounded deterministic puddle cells. Terrain collision is limited to the built-in ground plane.
		if (env_ground_show && weather_ground_wetness() > 0.02)
		{
			var wet = weather_ground_wetness();
			var celllevel = weather_water_level(wet);
			var puddles = false;
			for (var puddlecellx = cx * 4 - 10; puddlecellx <= cx * 4 + 10; puddlecellx++)
			for (var puddlecelly = cy * 4 - 10; puddlecelly <= cy * 4 + 10; puddlecelly++)
			{
				if (weather_hash(puddlecellx * 104729 + puddlecelly * 130363 + env_weather_seed * 8191) >= wet * 0.65)
					continue
				if (!puddles)
				{
					vbuffer_start()
					puddles = true
				}
				weather_add_puddle(puddlecellx * block_size, puddlecelly * block_size, ground, celllevel)
			}
			if (puddles)
				render_weather_puddle_vbuffer = vbuffer_done()
		}
		// Prepare native particle sprite buffers before opening the hail/fallback batch
		if (render_weather_rain_type = null && weather_rain_mode(env_weather))
			render_weather_rain_type = weather_particle_type("Rain")
		if (render_weather_snow_type = null && (weather_mode_contains(env_weather, "snow") || weather_mode_contains(env_weather, "blizzard")))
			render_weather_snow_type = weather_particle_type("Snow")
		var geometry = false;

        // Keep the total precipitation instance/geometry budget bounded even when several
        // weather families are enabled together (up to 900 particles overall).
        for (modeindex = 0; modeindex < array_length(modes); modeindex++)
        {
            mode = modes[modeindex]
            if (!weather_has_precipitation(mode))
                continue
            rain = weather_rain_mode(mode)
            hail = (mode = "hail")
            drizzle = (mode = "drizzle")
            blizzard = (mode = "blizzard")
            speed = block_size * (rain ? (drizzle ? 8 : (mode = "downpour" ? 25 : 18)) : (hail ? 24 : (blizzard ? 4.5 : 2.2)))
            gust = clamp(env_weather_gust + (blizzard ? 0.75 : 0), 0, 3)
            windtime = weather_wind_time(seconds, gustspeed, gust, env_weather_seed)
            amount = weather_particle_amount(env_weather_density, env_weather_intensity)
            amount = min(12, amount * (drizzle ? 0.45 : ((blizzard || mode = "downpour") ? 1.3 : 1)))
            amount /= max(1, layers)
            count = min(ceil(amount), floor(12 / max(1, layers)))

		for (var gx = cx - 2; gx <= cx + 2; gx++)
		for (var gy = cy - 2; gy <= cy + 2; gy++)
		for (var gz = cz - 1; gz <= cz + 1; gz++)
		for (var i = 0; i < count; i++)
		{
			var seed, xx, yy, zz, px, py, pz, wid, len, dxw, dyw, weight, splash, settled, fallSpeed, shear, flutter, phase;
			seed = gx * 104729 + gy * 130363 + gz * 155921 + i * 193939 + env_weather_seed * 8191 + modeindex * 318947
			// Separate fall speeds, altitude shear and phase offsets keep individual
			// flakes/drops from sliding as a synchronized sheet across the scene.
			fallSpeed = speed * (hail ? (0.88 + 0.24 * weather_hash(seed + 229)) :
				(rain ? (0.78 + 0.44 * weather_hash(seed + 229)) : (0.65 + 0.7 * weather_hash(seed + 229))))
			shear = weather_wind_shear((gz + 0.5) * cell, ground, cell)
			flutter = 0.015 + 0.02 * weather_hash(seed + 271)
			phase = weather_hash(seed + 313) * 2 * pi
			px = weather_hash(seed + 47) + windtime * windx * shear / cell
			py = weather_hash(seed + 79) + windtime * windy * shear / cell
			pz = weather_hash(seed + 127) - seconds * fallSpeed / cell
			if (!rain && !hail)
			{
				px += sin(seconds * (0.55 + weather_hash(seed + 347)) + phase) * flutter
				py += cos(seconds * (0.44 + weather_hash(seed + 379)) + phase) * flutter
			}
			xx = (gx + px - floor(px)) * cell
			yy = (gy + py - floor(py)) * cell
			zz = (gz + pz - floor(pz)) * cell
			weight = sqrt(clamp(amount - i, 0, 1)) * (0.78 + weather_hash(seed + 421) * 0.42)
			splash = -1
			settled = -1

			// Analytic plane impacts need no previous-frame state
			if (env_ground_show && gz = groundcell)
			{
				var falltime, impacttime, age, q;
				falltime = cell / fallSpeed
				impacttime = hail ? 0.28 : (rain ? 0.08 : (app.env_weather_climate[3] <= 0 ? 24 : 5))
				age = weather_impact_age(seconds, seed, falltime, impacttime)
				if (age < falltime)
					zz = ground + (falltime - age) * fallSpeed + (hail ? block_size * 0.03 * weight : 0)
				else
				{
					q = clamp((age - falltime) / impacttime, 0, 1)
					zz = ground + block_size * 0.03
					if (hail)
						zz += block_size * 0.28 * 4 * q * (1 - q)
					else if (rain)
						splash = q
					else
					{
						// Grounded snow stops drifting and fades into the authored cover
						var landed, landwind;
						landed = seconds - (age - falltime)
						landwind = weather_wind_time(landed, gustspeed, gust, env_weather_seed)
						px = weather_hash(seed + 47) + landwind * windx * shear / cell +
							sin(landed * (0.55 + weather_hash(seed + 347)) + phase) * flutter
						py = weather_hash(seed + 79) + landwind * windy * shear / cell +
							cos(landed * (0.44 + weather_hash(seed + 379)) + phase) * flutter
						xx = (gx + px - floor(px)) * cell
						yy = (gy + py - floor(py)) * cell
						settled = q
					}
				}
			}
			if (env_ground_show && zz <= ground)
				continue

			// Use native particle objects for rain and snow, including their ground impact
			// Missing or invalid bundled presets retain the old geometry as a safe fallback
			var ptype = rain ? render_weather_rain_type : render_weather_snow_type;
			if (!hail && ptype != null && ptype.sprite_vbuffer_amount > 0)
			{
				weather_particle_emit(ptype, xx, yy, zz, seed, weight, rain ? splash : settled, rain)
				continue
			}
			if (!geometry)
			{
				vbuffer_start()
				geometry = true
			}
			if (splash >= 0)
			{
				weather_add_splash(xx, yy, ground + block_size * 0.008, splash, weight)
				continue
			}
			if (settled >= 0)
			{
				weather_add_settled_snow(xx, yy, ground + block_size * 0.004, settled, weight)
				continue
			}
			if (hail)
			{
				weather_add_hail(xx, yy, zz, block_size * 0.03 * weight)
				continue
			}

			wid = block_size * (rain ? (drizzle ? 0.007 : 0.012) : 0.034) * weight
			len = block_size * (rain ? (drizzle ? 0.16 : 0.38) : 0.065) * (0.72 + 0.5 * weather_hash(seed + 463))
			dxw = rain ? windx * shear * weather_wind_strength(seconds, gustspeed, gust, env_weather_seed) * len / max(1, fallSpeed) : 0
			dyw = rain ? windy * shear * weather_wind_strength(seconds, gustspeed, gust, env_weather_seed) * len / max(1, fallSpeed) : 0
			weather_add_segment(xx, yy, zz, xx - dxw, yy - dyw, zz + len, wid)
		}
		}
		if (geometry)
			render_weather_vbuffer = vbuffer_done()

		if (flash > 0)
		{
			var strike, boltseed, bx, by, bz, nx, ny, nz, top, width;
			strike = floor(seconds / max(2, env_weather_lightning_interval))
			boltseed = env_weather_seed * 8191 + strike * 997
			// World anchors remain identical across camera cuts and render owners
			bx = (weather_hash(boltseed + 211) * 2 - 1) * block_size * 32
			by = (weather_hash(boltseed + 347) * 2 - 1) * block_size * 32
			top = block_size * (20 + weather_hash(boltseed + 503) * 16)
			bz = ground + top
			width = block_size * (0.025 + min(flash, 1) * 0.035)
			vbuffer_start()
			for (var segment = 0; segment < 8; segment++)
			{
				nx = bx + (weather_hash(boltseed + segment * 127 + 601) * 2 - 1) * block_size * 1.5
				ny = by + (weather_hash(boltseed + segment * 173 + 809) * 2 - 1) * block_size * 1.5
				nz = ground + top * (1 - (segment + 1) / 8)
				weather_add_segment(bx, by, bz, nx, ny, nz, width)
				if (segment = 2 || segment = 4)
					weather_add_segment(bx, by, bz, bx + block_size * 3, by - block_size * 2, bz - block_size * 4, width * 0.45)
				bx = nx
				by = ny
				bz = nz
			}
			render_weather_bolt_vbuffer = vbuffer_done()
		}
		render_weather_key = key
	}

	// Use the same geometry in color, camera-depth, light and auxiliary passes
	render_world_tl_reset()
	render_set_culling(false)
	shader_texture_surface = false
	render_set_texture(null, 0)
	render_set_uniform_int(e_uniform.IS_GROUND, 0)
	render_set_uniform_int(e_uniform.IS_SKY, 0)
	render_set_uniform_color(e_uniform.BLEND_COLOR, weather_rain_mode(env_weather) ? make_color_rgb(205, 218, 230) : c_white, 1)
	if (!render_fast_pass)
	{
		render_set_material_textures_none()
		render_set_uniform(e_uniform.ROUGHNESS, 1)
		render_set_uniform(e_uniform.SSAO, 0)
		render_set_uniform_int(e_uniform.GLOW, 0)
		render_set_uniform_int(e_uniform.GLOW_TEXTURE, 0)
		render_set_uniform_color(e_uniform.GLOW_COLOR, c_black, 0)
	}
	if (render_weather_vbuffer != null)
		vbuffer_render(render_weather_vbuffer)
	submit_batch()

	if (render_weather_puddle_vbuffer != null)
	{
		var frozen = clamp(weather_ground_ice() / max(0.001, weather_ground_wetness()), 0, 1);
		render_set_uniform_color(e_uniform.BLEND_COLOR, merge_color(make_color_rgb(66, 105, 155), make_color_rgb(179, 217, 239), frozen), 0.88 + frozen * 0.12)
		if (!render_fast_pass)
			render_set_uniform(e_uniform.ROUGHNESS, lerp(0.08, 0.34, frozen))
		vbuffer_render(render_weather_puddle_vbuffer)
		submit_batch()
		if (!render_fast_pass)
			render_set_uniform(e_uniform.ROUGHNESS, 1)
	}

	// The same native sprite renderer used by timeline Particle Spawners is
	// also used for the deterministic environment samples in every camera pass
	if (ds_list_size(render_weather_particle_list) > 0)
	{
		render_world_blocks_transparent = false
		shader_blend_color = c_white
		shader_blend_alpha = 1
		for (var p = 0; p < ds_list_size(render_weather_particle_list); p++)
			with (render_weather_particle_list[|p])
				render_world_particle()
		submit_batch()
		render_world_tl_reset()
		render_set_culling(false)
		shader_texture_surface = false
		render_set_texture(null, 0)
	}

	if (render_weather_bolt_vbuffer != null && flash > 0)
	{
		render_set_uniform_color(e_uniform.BLEND_COLOR, make_color_rgb(220, 230, 255), 1)
		if (!render_fast_pass)
		{
			render_set_uniform(e_uniform.EMISSIVE, 6 * flash)
			render_set_uniform(e_uniform.SSAO, 0)
			render_set_uniform(e_uniform.ROUGHNESS, 1)
			render_set_uniform_int(e_uniform.GLOW, 1)
			render_set_uniform_color(e_uniform.GLOW_COLOR, make_color_rgb(220, 230, 255), min(flash, 1))
		}
		vbuffer_render(render_weather_bolt_vbuffer)
		submit_batch()
	}
	if (!render_fast_pass)
	{
		render_set_uniform_int(e_uniform.GLOW, 0)
		render_set_uniform_int(e_uniform.GLOW_TEXTURE, 0)
		render_set_uniform_color(e_uniform.GLOW_COLOR, c_black, 0)
	}
	render_world_tl_reset()
}

function weather_add_segment(x1, y1, z1, x2, y2, z2, width)
{
	vbuffer_add_triangle_real(x1-width, y1, z1, x1+width, y1, z1, x2+width, y2, z2, 0,0, 1,0, 1,1)
	vbuffer_add_triangle_real(x1-width, y1, z1, x2+width, y2, z2, x2-width, y2, z2, 0,0, 1,1, 0,1)
	vbuffer_add_triangle_real(x1, y1-width, z1, x1, y1+width, z1, x2, y2+width, z2, 0,0, 1,0, 1,1)
	vbuffer_add_triangle_real(x1, y1-width, z1, x2, y2+width, z2, x2, y2-width, z2, 0,0, 1,1, 0,1)
}

function weather_add_hail(xx, yy, zz, radius)
{
	// Octahedral ice particles have actual volume from every view
	for (var face = 0; face < 4; face++)
	{
		var ax, ay, bx, by;
		ax = xx + lengthdir_x(radius, face * 90)
		ay = yy + lengthdir_y(radius, face * 90)
		bx = xx + lengthdir_x(radius, (face + 1) * 90)
		by = yy + lengthdir_y(radius, (face + 1) * 90)
		vbuffer_add_triangle_real(xx, yy, zz+radius, bx, by, zz, ax, ay, zz, 0.5,0, 1,1, 0,1)
		vbuffer_add_triangle_real(xx, yy, zz-radius, ax, ay, zz, bx, by, zz, 0.5,0, 0,1, 1,1)
	}
}

function weather_add_settled_snow(xx, yy, zz, age, weight)
{
	// Deposited flakes stay visible during the impact cycle instead of shrinking away.
	// Long-term accumulation is controlled by the authored ground snow-cover rate.
	var radius = block_size * 0.06 * max(0.85, 1 - age * 0.15) * weight;
	vbuffer_add_triangle_real(xx-radius, yy-radius, zz, xx+radius, yy-radius, zz, xx+radius, yy+radius, zz, 0,0, 1,0, 1,1)
	vbuffer_add_triangle_real(xx-radius, yy-radius, zz, xx+radius, yy+radius, zz, xx-radius, yy+radius, zz, 0,0, 1,1, 0,1)
}

function weather_add_splash(xx, yy, zz, age, weight)
{
	var radius, thickness;
	radius = block_size * (0.04 + age * 0.15)
	thickness = block_size * 0.012 * (1 - age) * weight
	for (var edge = 0; edge < 6; edge++)
	{
		var ax, ay, bx, by, cx, cy, dx, dy;
		ax = xx + lengthdir_x(radius, edge * 60)
		ay = yy + lengthdir_y(radius, edge * 60)
		bx = xx + lengthdir_x(radius, (edge + 1) * 60)
		by = yy + lengthdir_y(radius, (edge + 1) * 60)
		cx = xx + lengthdir_x(radius + thickness, edge * 60)
		cy = yy + lengthdir_y(radius + thickness, edge * 60)
		dx = xx + lengthdir_x(radius + thickness, (edge + 1) * 60)
		dy = yy + lengthdir_y(radius + thickness, (edge + 1) * 60)
		vbuffer_add_triangle_real(ax, ay, zz, bx, by, zz, dx, dy, zz, 0,0, 1,0, 1,1)
		vbuffer_add_triangle_real(ax, ay, zz, dx, dy, zz, cx, cy, zz, 0,0, 1,1, 0,1)
	}
}

// Voxel-shaped water level preview, not a serialized block or a terrain simulation.
function weather_add_puddle(xx, yy, ground, level)
{
	var radius, top;
	radius = block_size * 0.48
	top = ground + block_size * (8 - level) / 8
	vbuffer_add_triangle_real(xx-radius, yy-radius, top, xx+radius, yy-radius, top, xx+radius, yy+radius, top, 0,0, 1,0, 1,1)
	vbuffer_add_triangle_real(xx-radius, yy-radius, top, xx+radius, yy+radius, top, xx-radius, yy+radius, top, 0,0, 1,1, 0,1)
	for (var edge = 0; edge < 4; edge++)
	{
		var ax, ay, bx, by;
		ax = xx + lengthdir_x(radius * sqrt(2), 45 + edge * 90)
		ay = yy + lengthdir_y(radius * sqrt(2), 45 + edge * 90)
		bx = xx + lengthdir_x(radius * sqrt(2), 45 + (edge + 1) * 90)
		by = yy + lengthdir_y(radius * sqrt(2), 45 + (edge + 1) * 90)
		vbuffer_add_triangle_real(ax, ay, ground, bx, by, ground, bx, by, top, 0,0, 1,0, 1,1)
		vbuffer_add_triangle_real(ax, ay, ground, bx, by, top, ax, ay, top, 0,0, 1,1, 0,1)
	}
}
