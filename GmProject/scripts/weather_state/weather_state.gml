/// @desc Weather settings and deterministic samples shared by editor and render passes

// Multiple independent weather families can coexist (e.g. rain + snow).
function weather_mode_contains(modes, mode)
{
	return string_pos("+" + mode + "+", "+" + modes + "+") > 0
}

function weather_family(mode)
{
	if (mode = "rain" || mode = "drizzle" || mode = "downpour" || mode = "storm")
		return 1
	if (weather_mode_contains(mode, "snow") || weather_mode_contains(mode, "blizzard"))
		return 2
	if (mode = "mist" || mode = "fog")
		return 3
	return 0
}

function weather_mode_valid(mode)
{
	return (mode = "rain" || mode = "snow" || mode = "hail" || mode = "storm" ||
		mode = "drizzle" || mode = "downpour" || mode = "blizzard" || mode = "overcast" ||
		mode = "fog" || mode = "mist")
}

function weather_mode(mode)
{
	if (!is_string(mode))
		return "clear"
	var values = string_split_escaped(mode, "+");
	var result = "";
	for (var i = 0; i < array_length(values); i++)
	{
		var value = values[i];
		if (weather_mode_valid(value) && !weather_mode_contains(result, value))
		{
			if (result != "")
				result += "+"
			result += value
		}
		if (i >= 4)
			break
	}
	return result == "" ? "clear" : result
}

// Clicking a selected mode removes only that layer. Mutually exclusive
// intensities within the rain, snow, or mist family replace one another.
function weather_toggle_mode(current, requested)
{
	if (requested == "clear")
		return "clear"
	if (!weather_mode_valid(requested))
		return current
	current = weather_mode(current)
	var selected = weather_mode_contains(current, requested);
	var parts = string_split_escaped(current, "+");
	var result = "";
	for (var i = 0; i < array_length(parts); i++)
	{
		var part = parts[i];
		if (part == requested || !weather_mode_valid(part))
			continue
		if (weather_family(requested) != 0 && weather_family(part) == weather_family(requested))
			continue
		if (result != "")
			result += "+"
		result += part
	}
	if (!selected && array_length(string_split_escaped(result, "+")) < 5)
		result += (result == "" ? "" : "+") + requested
	return weather_mode(result)
}

function weather_has_precipitation(mode)
{
	return weather_mode_contains(mode, "rain") || weather_mode_contains(mode, "drizzle") ||
		weather_mode_contains(mode, "downpour") || weather_mode_contains(mode, "storm") ||
		weather_mode_contains(mode, "snow") || weather_mode_contains(mode, "blizzard") ||
		weather_mode_contains(mode, "hail")
}

function weather_number(val, fallback, low, high)
{
	if (!is_real(val) || val != val || abs(val) > 1000000000000)
		return fallback
	return clamp(val, low, high)
}

function weather_project_reset()
{
	env_weather = "clear"
	env_weather_density = 1
	env_weather_intensity = 1
	env_weather_gust = 0
	env_weather_lightning = 1
	env_weather_lightning_interval = 8
	env_weather_seed = 0
	env_weather_snow = 0
	env_weather_wetness = 0
	env_weather_snow_rate = 0
	env_weather_snow_start = 0
	env_weather_temperature = 20
	env_weather_climate = [0, 0, 0, 20]
}

function weather_apply_environment(envobj)
{
	env_weather = weather_mode(envobj.value[e_value.ENV_WEATHER_MODE])
	env_weather_density = round(weather_number(envobj.value[e_value.ENV_WEATHER_DENSITY], 1, 0, 2))
	env_weather_intensity = weather_number(envobj.value[e_value.ENV_WEATHER_INTENSITY], 1, 0, 1)
	env_weather_gust = weather_number(envobj.value[e_value.ENV_WEATHER_GUST], 0, 0, 3)
	env_weather_lightning = weather_number(envobj.value[e_value.ENV_WEATHER_LIGHTNING], 1, 0, 2)
	env_weather_lightning_interval = weather_number(envobj.value[e_value.ENV_WEATHER_LIGHTNING_INTERVAL], 8, 2, 120)
	env_weather_seed = round(weather_number(envobj.value[e_value.ENV_WEATHER_SEED], 0, 0, 65535))
	env_weather_snow = weather_number(envobj.value[e_value.ENV_WEATHER_SNOW], 0, 0, 1)
	env_weather_wetness = weather_number(envobj.value[e_value.ENV_WEATHER_WETNESS], 0, 0, 1)
	env_weather_snow_rate = weather_number(envobj.value[e_value.ENV_WEATHER_SNOW_RATE], 0, 0, 1)
	env_weather_snow_start = weather_number(envobj.value[e_value.ENV_WEATHER_SNOW_START], 0, 0, 3600)
	env_weather_temperature = weather_number(envobj.value[e_value.ENV_WEATHER_TEMPERATURE], 20, -50, 50)
}

function weather_render_startup()
{
	globalvar render_weather_bolt_vbuffer, render_weather_puddle_vbuffer, render_weather_particle_list, render_weather_type_list;
	globalvar render_weather_rain_type, render_weather_snow_type, weather_creating_particle_type;
	render_weather_bolt_vbuffer = null
	render_weather_puddle_vbuffer = null
	render_weather_particle_list = ds_list_create()
	render_weather_type_list = ds_list_create()
	render_weather_rain_type = null
	render_weather_snow_type = null
	weather_creating_particle_type = false
}

function weather_render_clear_frame()
{
	while (ds_list_valid(render_weather_particle_list) && ds_list_size(render_weather_particle_list) > 0)
		with (render_weather_particle_list[|0])
			instance_destroy()

	if (render_weather_bolt_vbuffer != null)
		vbuffer_destroy(render_weather_bolt_vbuffer)
	render_weather_bolt_vbuffer = null
	if (render_weather_puddle_vbuffer != null)
		vbuffer_destroy(render_weather_puddle_vbuffer)
	render_weather_puddle_vbuffer = null
}

function weather_render_free()
{
	weather_render_clear_frame()
	while (ds_list_valid(render_weather_type_list) && ds_list_size(render_weather_type_list) > 0)
		with (render_weather_type_list[|0])
			instance_destroy()
	render_weather_rain_type = null
	render_weather_snow_type = null
}

// Load appearance directly from the shipped native .miparticles preset.
// Do not invoke particles_load/project_load_start: those are interactive project loaders.
function weather_particle_type(preset)
{
	var fn = particles_directory + "Weather/" + preset + ".miparticles";
	if (!file_exists_lib(fn))
		return null
	var root = json_load(fn);
	if (!ds_map_valid(root))
		return null
	var particles = root[?"particles"];
	var result = null;
	if (ds_map_valid(particles))
	{
		var types = particles[?"types"];
		if (ds_list_valid(types) && ds_list_size(types) > 0)
		{
			var src = types[|0];
			if (ds_map_valid(src) && src[?"temp_type"] = "template")
			{
				var name = value_get_string(src[?"sprite_template"], "");
				var template = particle_template_map[?name];
				var res = res_eval(project_pack_res);
				if (instance_exists(template) && template.frames > 0 &&
					ds_map_valid(res.particle_texture_atlas_map) && !is_undefined(res.particle_texture_atlas_map[?name]))
				{
					weather_creating_particle_type = true
					result = new_obj(obj_particle_type)
					weather_creating_particle_type = false
					result.creator = app
					result.temp = particle_template
					result.sprite_template = name
					result.sprite_template_tex = project_pack_res
					result.sprite_template_random_frame = value_get_real(src[?"sprite_template_random_frame"], false)
					result.scale = value_get_real(src[?"scale"], 1)
					result.scale_israndom = value_get_real(src[?"scale_israndom"], false)
					result.scale_random_min = value_get_real(src[?"scale_random_min"], result.scale)
					result.scale_random_max = value_get_real(src[?"scale_random_max"], result.scale)
					result.alpha = value_get_real(src[?"alpha"], 1)
					result.alpha_israndom = value_get_real(src[?"alpha_israndom"], false)
					result.alpha_random_min = value_get_real(src[?"alpha_random_min"], result.alpha)
					result.alpha_random_max = value_get_real(src[?"alpha_random_max"], result.alpha)
					result.color = value_get_color(src[?"color"], c_white)
					ds_list_add(render_weather_type_list, result)
					with (result)
						ptype_update_sprite_vbuffers()
				}
			}
		}
	}
	ds_map_destroy(root)
	return result
}

// Native particle instances sampled at exact timeline time; no simulation replay
// or global random-number state is needed when scrubbing or exporting.
function weather_particle_emit(ptype, xx, yy, zz, seed, weight, impact, rain)
{
	var pt = particle_create_native(app, ptype, floor(weather_seconds() * 60));
	pt.pos = vec3(xx, yy, zz)
	pt.rot = vec3(0)
	pt.color = ptype.color
	pt.scale = max(0.01, (ptype.scale_israndom ? lerp(ptype.scale_random_min, ptype.scale_random_max, weather_hash(seed + 487)) : ptype.scale) * weight)
	pt.alpha = clamp(ptype.alpha_israndom ? lerp(ptype.alpha_random_min, ptype.alpha_random_max, weather_hash(seed + 541)) : ptype.alpha, 0, 1)
	pt.sprite_angle = rain && impact < 0 ? 0 : weather_hash(seed + 593) * 360
	pt.frame = ptype.sprite_template_random_frame ? floor(weather_hash(seed + 613) * ptype.sprite_vbuffer_amount) : 0
	if (impact >= 0)
	{
		pt.alpha *= rain ? 1 - impact : 1 - impact * 0.10
		pt.scale *= rain ? 1 + impact : 1
		if (rain)
			pt.frame = min(ptype.sprite_vbuffer_amount - 1, floor(impact * ptype.sprite_vbuffer_amount))
	}
	// Falling rain is stretched vertically; grounded particles are laid on the ground plane
	pt.weather_ground_particle = impact >= 0
	pt.weather_sprite_scale = rain && impact < 0 ? vec3(pt.scale * 0.17, pt.scale, pt.scale * 1.7) : vec3(pt.scale)
	ds_list_add(render_weather_particle_list, pt)
}

// Integer products stay below 2^53, without consuming the application's random stream
function weather_hash(seed)
{
	seed = mod_fix(floor(seed), 2147483647)
	seed = mod_fix(seed * 48271 + 1, 2147483647)
	seed = mod_fix(seed * 48271 + 1, 2147483647)
	return seed / 2147483647
}

function weather_seconds()
{
	return weather_number(app.timeline_marker / max(1, app.project_tempo), 0, 0, 1000000000)
}

function weather_particle_amount(density, intensity)
{
	return (4 + 4 * round(weather_number(density, 1, 0, 2))) * weather_number(intensity, 1, 0, 1)
}

function weather_rain_mode(mode)
{
	return weather_mode_contains(mode, "rain") || weather_mode_contains(mode, "storm") ||
		weather_mode_contains(mode, "drizzle") || weather_mode_contains(mode, "downpour")
}

function weather_cloud_amount(mode, intensity)
{
	if (string_pos("+", mode) > 0)
	{
		var parts = string_split_escaped(mode, "+");
		var combined = 0;
		for (var i = 0; i < array_length(parts); i++)
			combined += weather_cloud_amount(parts[i], intensity)
		return clamp(combined, 0, 1)
	}
	var amount = 0;
	switch (mode)
	{
		case "drizzle": amount = 0.25; break
		case "rain": amount = 0.4; break
		case "snow": amount = 0.4; break
		case "hail": amount = 0.6; break
		case "overcast": amount = 0.75; break
		case "mist": amount = 0.16; break
		case "fog": amount = 0.36; break
		case "downpour": amount = 0.85; break
		case "blizzard": amount = 0.9; break
		case "storm": amount = 1; break
	}
	return amount * weather_number(intensity, 1, 0, 1)
}

// A primary rainbow needs liquid droplets and direct sun below 42 degrees.
// Residual wetness permits a short post-rain window; wetness is a proxy,
// not a full atmospheric humidity simulation.
function weather_rainbow_strength(mode, intensity, wetness, ice, sunheight)
{
	if (sunheight <= 0 || sunheight >= sin(degtorad(42)))
		return 0
	if (weather_mode_contains(mode, "storm") || weather_mode_contains(mode, "downpour"))
		return 0
	var droplets = max(0, wetness - ice - 0.04) * 0.65;
	if (weather_rain_mode(mode))
		droplets = max(droplets, intensity * 0.7)
	var sunlight = max(0, 1 - weather_cloud_amount(mode, intensity) / 0.8);
	return clamp(droplets * sunlight * 0.5, 0, 0.45)
}

function weather_cloud_scale()
{
	if (!render_weather_enabled || !render_background)
		return 1
	return 1 + weather_cloud_amount(app.env_weather, app.env_weather_intensity) * 1.5
}

// Authored timeline buildup has the same value after forward, reverse and random seeks
function weather_snow_cover(base, rate, start, seconds)
{
	var elapsed = max(0, seconds - weather_number(start, 0, 0, 3600));
	return clamp(weather_number(base, 0, 0, 1) + weather_number(rate, 0, 0, 1) * elapsed / 60, 0, 1)
}

function weather_ground_snow()
{
	if (!render_weather_enabled || !render_background)
		return 0
	return app.env_weather_climate[0]
}

// Celsius base temperature is authored. Snow/blizzard cool the air according to
// their intensity; warm keyframes can prevent freezing even during snowfall.
function weather_effective_temperature(mode, intensity, temperature)
{
	var cooling = 0;
	if (weather_mode_contains(mode, "snow") || weather_mode_contains(mode, "blizzard"))
		cooling = 25 * intensity
	else if (weather_rain_mode(mode))
		cooling = 5 * intensity
	return clamp(temperature - cooling, -60, 60)
}

// Integrate deterministic ground-plane climate between timeline samples.
// State: snow cover, pooled water, ice fraction, effective temperature.
function weather_climate_step(state, mode, intensity, temperature, rate, start, fromsec, tosec)
{
	var duration, cold, snowing, rain, melt, deposit, water, snow, ice;
	duration = max(0, tosec - fromsec) / 60
	cold = weather_effective_temperature(mode, intensity, temperature)
	snowing = weather_mode_contains(mode, "snow") || weather_mode_contains(mode, "blizzard")
	rain = weather_rain_mode(mode)
	snow = state[0]
	water = state[1]
	ice = state[2]
	deposit = 0
	if (cold <= 0 && snowing)
		deposit = max(0.18 * intensity, rate) * max(0, tosec - max(fromsec, start)) / 60
	else if (cold <= 0 && rate > 0)
		deposit = rate * max(0, tosec - max(fromsec, start)) / 60
	snow = clamp(snow + deposit, 0, 1)
	// At subzero temperatures settled snow persists. Warmer air melts it slowly.
	melt = min(snow, max(0, cold) * 0.016 * duration)
	snow -= melt
	water = clamp(water + melt * 0.6, 0, 1)
	if (rain)
		water = clamp(water + intensity * (weather_mode_contains(mode, "downpour") || weather_mode_contains(mode, "storm") ? 0.45 : 0.22) * duration, 0, 1)
	else if (cold > 0)
		water = max(0, water - (0.035 + cold * 0.006) * duration)
	if (cold <= 0)
		ice = min(water, ice + (-cold + 1) * 0.05 * duration)
	else
		ice = max(0, ice - cold * 0.045 * duration)
	return [snow, water, min(water, ice), cold]
}

function weather_climate()
{
	var seconds, state, keys, current, next, fromsec, tosec, temp;
	seconds = weather_seconds()
	if (timeline_environment = null || !timeline_environment.animated || !ds_list_size(timeline_environment.keyframe_list))
		return weather_climate_step([env_weather_snow, env_weather_wetness, 0, env_weather_temperature],
			env_weather, env_weather_intensity, env_weather_temperature, env_weather_snow_rate, env_weather_snow_start, 0, seconds)
	keys = timeline_environment.keyframe_list
	current = keys[|0]
	state = [current.value[e_value.ENV_WEATHER_SNOW], current.value[e_value.ENV_WEATHER_WETNESS], 0, env_weather_temperature]
	fromsec = 0
	for (var i = 0; i < ds_list_size(keys); i++)
	{
		current = keys[|i]
		next = keys[|min(i + 1, ds_list_size(keys) - 1)]
		tosec = (current = next) ? seconds : min(seconds, next.position / max(1, project_tempo))
		temp = weather_number(current.value[e_value.ENV_WEATHER_TEMPERATURE], 20, -50, 50)
		if (next != current)
			temp = lerp(temp, weather_number(next.value[e_value.ENV_WEATHER_TEMPERATURE], 20, -50, 50),
				clamp((tosec - fromsec) / max(0.001, (next.position - current.position) / max(1, project_tempo)), 0, 1) * 0.5)
		state = weather_climate_step(state, weather_mode(current.value[e_value.ENV_WEATHER_MODE]),
			weather_number(current.value[e_value.ENV_WEATHER_INTENSITY], 1, 0, 1), temp,
			weather_number(current.value[e_value.ENV_WEATHER_SNOW_RATE], 0, 0, 1),
			weather_number(current.value[e_value.ENV_WEATHER_SNOW_START], 0, 0, 3600), fromsec, tosec)
		if (tosec >= seconds)
			break
		// Explicit snow/wetness edits override that channel at the next key.
		if (current.value[e_value.ENV_WEATHER_SNOW] != next.value[e_value.ENV_WEATHER_SNOW])
			state[@0] = next.value[e_value.ENV_WEATHER_SNOW]
		if (current.value[e_value.ENV_WEATHER_WETNESS] != next.value[e_value.ENV_WEATHER_WETNESS])
			state[@1] = next.value[e_value.ENV_WEATHER_WETNESS]
		fromsec = tosec
	}
	state[@3] = weather_effective_temperature(env_weather, env_weather_intensity, env_weather_temperature)
	return state
}

function weather_ground_wetness()
{
	return (render_weather_enabled && render_background) ? app.env_weather_climate[1] : 0
}

function weather_ground_ice()
{
	return (render_weather_enabled && render_background) ? app.env_weather_climate[2] : 0
}

// Native water levels: 7 is the shallowest, 0 is the fullest.
function weather_water_level(water)
{
	return 7 - floor(clamp(water, 0, 1) * 7)
}

function weather_impact_age(seconds, seed, falltime, linger)
{
	return mod_fix(seconds + weather_hash(seed + 181) * (falltime + linger), falltime + linger)
}

// Integral of nonnegative gust velocity, rather than multiplying position by a varying speed
function weather_wind_time(seconds, speed, gust, seed)
{
	var phase, frequency;
	phase = weather_hash(seed + 41) * 2 * pi
	frequency = max(0.05, abs(speed)) * 2 * pi
	return seconds * (1 + gust * 0.5) + gust * 0.5 * (cos(phase) - cos(seconds * frequency + phase)) / frequency
}

function weather_wind_strength(seconds, speed, gust, seed)
{
	var phase, frequency;
	phase = weather_hash(seed + 41) * 2 * pi
	frequency = max(0.05, abs(speed)) * 2 * pi
	return 1 + gust * 0.5 * (1 + sin(seconds * frequency + phase))
}

/*
 * Height-dependent surface-to-sky shear. Bounded so calm weather and low-end
 * hardware remain deterministic; the same value is used by both rain streak
 * inclination and the displacement of each particle.
 */
function weather_wind_shear(height, ground, cell)
{
	return 0.65 + 0.65 * clamp((height - ground) / max(1, cell * 6), 0, 1)
}

// Dimensionless optical haze from weather and authored surface moisture.
// Wind disperses the low layer, while two slow, seed-stable oscillations
// prevent visibly periodic frame-to-frame fog pulsing. Zero for a dry clear sky.
function weather_fog_haze(mode, intensity, wetness, wind, seconds, seed)
{
	var cover, moisture, damp, retention, phase, variation;
	cover = weather_cloud_amount(mode, weather_number(intensity, 0, 0, 1))
	moisture = weather_number(wetness, 0, 0, 1)
	damp = cover * 0.47 + moisture * 0.32
	if (weather_rain_mode(mode))
		damp += 0.1 * weather_number(intensity, 0, 0, 1)
	if (mode = "snow" || mode = "blizzard")
		damp += 0.14 * weather_number(intensity, 0, 0, 1)
	if (weather_mode_contains(mode, "mist"))
		damp += 0.42 * weather_number(intensity, 0, 0, 1)
	if (weather_mode_contains(mode, "fog"))
		damp += 0.78 * weather_number(intensity, 0, 0, 1)
	if (damp <= 0)
		return 0
	retention = 1 - 0.35 * clamp(weather_number(wind, 0, 0, 100) / 8, 0, 1)
	phase = weather_hash(seed + 911) * 2 * pi
	variation = 1 + sin(seconds * 0.12 + phase) * 0.055 + sin(seconds * 0.039 + phase * 1.9) * 0.035
	return clamp(damp * retention * variation, 0, 0.9)
}

// Each strike is indexed by absolute timeline time, so seeks and reverse playback agree
function weather_flash(seconds, interval, seed)
{
	var strike, age, first, second;
	interval = max(2, interval)
	strike = floor(seconds / interval)
	age = seconds - strike * interval - interval * (0.25 + weather_hash(seed + strike * 997 + 3) * 0.5)
	if (age < 0 || age > 0.32)
		return 0
	first = max(0, 1 - age / 0.12)
	second = max(0, 1 - abs(age - 0.21) / 0.09) * 0.65
	return max(first * first, second)
}

function weather_lightning_at_frame()
{
	if (!weather_mode_contains(app.env_weather, "storm"))
		return 0
	return weather_flash(weather_seconds(), app.env_weather_lightning_interval, app.env_weather_seed) *
		app.env_weather_lightning * app.env_weather_intensity
}

// Called after the normal environment colors are recalculated; never writes saved source colors
function weather_update_lighting()
{
    return 0 // Retained for legacy load/save compatibility; never alters current lighting.
	var clouds = weather_cloud_amount(env_weather, env_weather_intensity);
	if (clouds > 0)
	{
		env_ambient_color_final = merge_color(env_ambient_color_final, make_color_rgb(45, 52, 65), clouds * 0.55)
		env_sky_color_final = merge_color(env_sky_color_final, make_color_rgb(31, 37, 49), clouds * 0.85)
		if (env_sky_clouds_show)
			env_sky_clouds_final = merge_color(env_sky_clouds_final, weather_mode_contains(env_weather, "storm") ? c_black : make_color_rgb(67, 77, 92), clouds)
		// Existing fog follows the prevailing sky and storm color without
		// overwriting the user's saved fog color or enabling fog against their choice.
		if (env_fog_show && !env_fog_color_custom)
			env_fog_color_final = merge_color(env_fog_color_final, env_sky_color_final, clouds * 0.65)
		// These values are rebuilt from authored sunlight every update
		env_light_data[4] *= 1 - clouds * 0.75
		env_light_data[5] *= 1 - clouds * 0.75
		env_light_data[6] *= 1 - clouds * 0.75
	}
	// Natural mist is pale during daylight and blue-grey at night. Never
	// overwrite custom fog/object colors; these are derived render colors only.
	if ((weather_mode_contains(env_weather, "fog") || weather_mode_contains(env_weather, "mist")) && env_fog_show && !env_fog_color_custom)
	{
		var fogtint, wind, haze;
		wind = (env_wind && setting_wind_enable) ? env_wind_directional_strength : 0
		haze = weather_fog_haze(env_weather, env_weather_intensity, env_weather_climate[1],
			wind, weather_seconds(), env_weather_seed)
		fogtint = merge_color(make_color_rgb(194, 203, 209), make_color_rgb(91, 103, 125), env_night_alpha)
		env_fog_color_final = merge_color(env_fog_color_final, fogtint, clamp(haze * 0.65, 0, 0.6))
	}
	if (env_fog_show && !env_fog_custom_object_color)
		env_fog_object_color_final = env_fog_color_final
	var flash = clamp(weather_lightning_at_frame(), 0, 1);
	if (flash <= 0)
		return 0
	env_ambient_color_final = merge_color(env_ambient_color_final, c_white, flash * 0.8)
	env_sky_color_final = merge_color(env_sky_color_final, make_color_rgb(220, 230, 255), flash * 0.7)
}

// Author the cover over time with Environment keyframes; no playback-history accumulation
function weather_ground_height()
{
	if (!render_weather_enabled || !render_background)
		return 0
	return block_size * 0.125 * weather_ground_snow()
}

function weather_interface_startup()
{
	tbx_weather_intensity = new_textbox_decimals()
	tbx_weather_intensity.suffix = "%"
	tbx_weather_gust = new_textbox_decimals()
	tbx_weather_gust.suffix = "%"
	tbx_weather_lightning = new_textbox_decimals()
	tbx_weather_lightning.suffix = "%"
	tbx_weather_lightning_interval = new_textbox_decimals()
	tbx_weather_lightning_interval.suffix = " s"
	tbx_weather_seed = new_textbox_integer()
	tbx_weather_snow = new_textbox_decimals()
	tbx_weather_snow.suffix = "%"
	tbx_weather_wetness = new_textbox_decimals()
	tbx_weather_wetness.suffix = "%"
	tbx_weather_snow_rate = new_textbox_decimals()
	tbx_weather_snow_rate.suffix = "% / min"
	tbx_weather_snow_start = new_textbox_decimals()
	tbx_weather_snow_start.suffix = " s"
	tbx_weather_temperature = new_textbox_decimals()
	tbx_weather_temperature.suffix = " °C"
}
