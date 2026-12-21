function env_sky_update()
{
	if (!env_fog_color_custom) // Fog color
	{
		var biome, nextbiome, biomefog, nextfog, fogstart, fogend;
		biome = find_biome(env_biome)
		nextbiome = biome
		if (env_biome_mix > 0)
			nextbiome = find_biome(env_biome_next)
		
		biomefog = false
		nextfog = false
		
		if (biome != null)
			biomefog = biome.fog_enabled
		if (nextbiome != null)
			nextfog = nextbiome.fog_enabled

		env_fog_color_final = env_sky_color_final
		
		if (env_dimension = "overworld")
		{
			fogstart = biomefog ? merge_color(biome.fog_color, env_night_sky_color, env_night_alpha) : env_sky_color_final
			fogend = nextfog ? merge_color(nextbiome.fog_color, env_night_sky_color, env_night_alpha) : env_sky_color_final
			env_fog_color_final = merge_color(fogstart, fogend, env_biome_mix)
		}
			
		if (!env_background_image_show)
		{
			env_fog_color_final = merge_color(env_fog_color_final, merge_color(env_fog_color_final, 0, 0.95), env_night_alpha)
			env_fog_color_final = merge_color(env_fog_color_final, c_fog_bright, (1 - env_night_alpha) * 0.470588)
			env_fog_color_final = merge_color(env_fog_color_final, c_fog_night, env_night_alpha)
			
			if (env_twilight)
			{
				var camxyangle, p;
				camxyangle = point_direction(cam_from[X], cam_from[Y], cam_to[X], cam_to[Y]) - env_sky_rotation
				
				// Sunset
				p = clamp(0, 1 - abs(angle_difference_fix(camxyangle, 270)) / 180, 1)
				env_fog_color_final = merge_color(env_fog_color_final, merge_color(c_sunset_start, c_sunset_end, env_sunset_alpha), env_sunset_alpha * p)
				
				// Sunrise
				p = clamp(0, 1 - abs(angle_difference_fix(camxyangle, 90)) / 180, 1)
				env_fog_color_final = merge_color(env_fog_color_final, merge_color(c_sunset_start, c_sunset_end, env_sunrise_alpha), env_sunrise_alpha * p)
			}
		}
		
		if (env_dimension != "overworld")
		{
			fogstart = biomefog ? biome.fog_color : env_fog_color_final
			fogend = nextfog ? nextbiome.fog_color : env_fog_color_final
			env_fog_color_final = merge_color(fogstart, fogend, env_biome_mix)
		}
	}
	
	if (env_fog_custom_object_color)
		env_fog_object_color_final = env_fog_object_color
	else
		env_fog_object_color_final = env_fog_color_final
	
	// Clouds
	var alphay;
	if (env_sky_clouds_mode = "faded")
		alphay = percent(cam_from[Z], env_sky_clouds_offset_z, env_sky_clouds_offset_z - 250)
	else
		alphay = 1
	
	env_clouds_alpha = env_sky_clouds_mode = "faded" ? (1 - min(env_night_alpha, 0.95)) * alphay : 0.8 //(.8 - min(env_night_alpha, 0.75) * alphay)
	env_sky_clouds_final = merge_color(env_sky_clouds_color, env_night_sky_clouds_color, env_night_alpha)
	var cloudweather, cloudlayers, cloudtint;
	cloudweather = (render_weather_enabled && render_background) ? weather_cloud_amount(env_weather, env_weather_intensity) : 0
	cloudlayers = 1 + floor(cloudweather * 3)
	cloudtint = weather_mode_contains(env_weather, "storm") ? c_black : (weather_mode_contains(env_weather, "blizzard") ? make_color_rgb(78, 88, 103) : make_color_rgb(24, 29, 39))
	env_sky_clouds_final = merge_color(env_sky_clouds_final, cloudtint, cloudweather)
	env_clouds_alpha = lerp(env_clouds_alpha, 1, cloudweather)
	if (cloudweather > 0)
		env_sky_clouds_final = merge_color(env_sky_clouds_final, make_color_rgb(215, 225, 255), clamp(weather_lightning_at_frame(), 0, 1) * 0.85)
	env_sky_clouds_vbuffer_pos = []
	
    var size, offset, xo, yo, num, xx, i, clouddrift, windtime, windgust;
    size = max(1, env_sky_clouds_size_xy * 256)
    offset = mod_fix(env_sky_clouds_speed * (env_time * 0.25 + env_sky_time * 100) + env_sky_clouds_offset_y, size)
    clouddrift = 0
    var offsets = [];
    if (render_weather_enabled && render_background && cloudweather > 0)
    {
        // All layers derive their absolute displacement from the same time
        // integral but have height-dependent shear and distinct seeded gusts.
        windgust = weather_number(env_weather_gust, 0, 0, 3)
        windtime = weather_wind_time(weather_seconds(),weather_number(env_wind_directional_speed,0.2,0,10),windgust,env_weather_seed)
        var airflow = block_size * (0.4 + cloudweather * 0.6);
        if (env_wind && setting_wind_enable)
            airflow += block_size * weather_number(env_wind_directional_strength,1.5,0,100) * 0.35
        clouddrift = airflow * windtime
        for (var layer = 0; layer < cloudlayers; layer++)
        {
            var drift = clouddrift;
            if (layer > 0)
                drift = airflow * (1+layer*.22) * weather_wind_time(weather_seconds(),
                    weather_number(env_wind_directional_speed,.2,0,10)*(1+layer*.13),windgust,
                    env_weather_seed+layer*7919)
            var direction = env_wind_direction+layer*9;
            array_push(offsets,[mod_fix(lengthdir_x(drift,direction)+size*.27*layer,size),
                mod_fix(lengthdir_y(drift,direction)+size*.41*layer+offset,size)])
        }
    }
    else
        offsets = [[0,offset]]
    // Floor, rather than truncation, keeps tiling continuous across negative
    // world coordinates. Wrap each layer inside a tile, not across the scene.
    xo = floor(cam_from[X]/size)*size
    yo = floor(cam_from[Y]/size)*size
    // Include one tile of guard coverage for advection and arbitrary phase.
    num = min(max(size*2,(ceil(env_fog_distance/size)+2)*size),size*8)
	xx = -num
	i = 0
	
	while (xx < num)
	{
		var yy = -num;
		while (yy < num)
		{
			// Shifted thick layers close gaps without replacing the user's cloud texture
			for (var layer = 0; layer < cloudlayers; layer++)
			{
				env_sky_clouds_vbuffer_pos[i] = point3D(xx + xo + offsets[layer][0],
                    yy + yo + offsets[layer][1], env_sky_clouds_offset_z + max(32, env_sky_clouds_size_z) * layer * 1.5)
				i++
			}
			yy += size
		}
		xx += size
	}
}
