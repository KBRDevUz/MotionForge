/// @desc Weather settings and deterministic samples shared by editor and render passes

function weather_mode(mode)
{
	if (mode = "rain" || mode = "snow" || mode = "hail" || mode = "storm")
		return mode
	return "clear"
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
}

function weather_render_startup()
{
	globalvar render_weather_bolt_vbuffer;
	render_weather_bolt_vbuffer = null
}

function weather_render_free()
{
	if (render_weather_bolt_vbuffer != null)
		vbuffer_destroy(render_weather_bolt_vbuffer)
	render_weather_bolt_vbuffer = null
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
	if (app.env_weather != "storm")
		return 0
	return weather_flash(weather_seconds(), app.env_weather_lightning_interval, app.env_weather_seed) *
		app.env_weather_lightning * app.env_weather_intensity
}

// Called after the normal environment colors are recalculated; never writes saved source colors
function weather_update_lighting()
{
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
	return block_size * 0.125 * clamp(app.env_weather_snow, 0, 1)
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
}
