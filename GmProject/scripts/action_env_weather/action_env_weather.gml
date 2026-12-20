/// @desc Edits weather through the native Environment timeline, or project state when absent

function action_env_weather(mode)
{
	mode = weather_mode(mode)
	if (!history_undo && !history_redo)
		mode = weather_toggle_mode(env_weather, mode)
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather, false)
			tl_value_set(e_value.ENV_WEATHER_MODE, mode, false)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather, env_weather, mode, false)
	}
	env_weather = mode
	render_samples = -1
	view_changed()
}

function action_env_weather_density(density)
{
	density = round(weather_number(density, 1, 0, 2))
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_density, false)
			tl_value_set(e_value.ENV_WEATHER_DENSITY, density, false)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_density, env_weather_density, density, false)
	}
	env_weather_density = density
	render_samples = -1
	view_changed()
}

function action_env_weather_intensity(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_intensity, true)
			tl_value_set(e_value.ENV_WEATHER_INTENSITY, value / 100, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_intensity, env_weather_intensity, weather_number(env_weather_intensity * add + value / 100, 1, 0, 1), true)
	}
	else
		value *= 100
	env_weather_intensity = weather_number(env_weather_intensity * add + value / 100, 1, 0, 1)
	render_samples = -1
	view_changed()
}

function action_env_weather_gust(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_gust, true)
			tl_value_set(e_value.ENV_WEATHER_GUST, value / 100, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_gust, env_weather_gust, weather_number(env_weather_gust * add + value / 100, 0, 0, 3), true)
	}
	else
		value *= 100
	env_weather_gust = weather_number(env_weather_gust * add + value / 100, 0, 0, 3)
	render_samples = -1
	view_changed()
}

function action_env_weather_lightning(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_lightning, true)
			tl_value_set(e_value.ENV_WEATHER_LIGHTNING, value / 100, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_lightning, env_weather_lightning, weather_number(env_weather_lightning * add + value / 100, 1, 0, 2), true)
	}
	else
		value *= 100
	env_weather_lightning = weather_number(env_weather_lightning * add + value / 100, 1, 0, 2)
	render_samples = -1
	view_changed()
}

function action_env_weather_lightning_interval(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_lightning_interval, true)
			tl_value_set(e_value.ENV_WEATHER_LIGHTNING_INTERVAL, value, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_lightning_interval, env_weather_lightning_interval, weather_number(env_weather_lightning_interval * add + value, 8, 2, 120), true)
	}
	env_weather_lightning_interval = weather_number(env_weather_lightning_interval * add + value, 8, 2, 120)
	render_samples = -1
	view_changed()
}

function action_env_weather_seed(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_seed, true)
			tl_value_set(e_value.ENV_WEATHER_SEED, value, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_seed, env_weather_seed, round(weather_number(env_weather_seed * add + value, 0, 0, 65535)), true)
	}
	env_weather_seed = round(weather_number(env_weather_seed * add + value, 0, 0, 65535))
	render_samples = -1
	view_changed()
}

function action_env_weather_snow(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_snow, true)
			tl_value_set(e_value.ENV_WEATHER_SNOW, value / 100, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_snow, env_weather_snow, weather_number(env_weather_snow * add + value / 100, 0, 0, 1), true)
	}
	else
		value *= 100
	env_weather_snow = weather_number(env_weather_snow * add + value / 100, 0, 0, 1)
	render_samples = -1
	view_changed()
}

function action_env_weather_wetness(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_wetness, true)
			tl_value_set(e_value.ENV_WEATHER_WETNESS, value / 100, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_wetness, env_weather_wetness, weather_number(env_weather_wetness * add + value / 100, 0, 0, 1), true)
	}
	else
		value *= 100
	env_weather_wetness = weather_number(env_weather_wetness * add + value / 100, 0, 0, 1)
	render_samples = -1
	view_changed()
}

function action_env_weather_snow_rate(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_snow_rate, true)
			tl_value_set(e_value.ENV_WEATHER_SNOW_RATE, value / 100, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_snow_rate, env_weather_snow_rate, weather_number(env_weather_snow_rate * add + value / 100, 0, 0, 1), true)
	}
	else
		value *= 100
	env_weather_snow_rate = weather_number(env_weather_snow_rate * add + value / 100, 0, 0, 1)
	render_samples = -1
	view_changed()
}

function action_env_weather_snow_start(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_snow_start, true)
			tl_value_set(e_value.ENV_WEATHER_SNOW_START, value, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_snow_start, env_weather_snow_start, weather_number(env_weather_snow_start * add + value, 0, 0, 3600), true)
	}
	env_weather_snow_start = weather_number(env_weather_snow_start * add + value, 0, 0, 3600)
	render_samples = -1
	view_changed()
}


function action_env_weather_temperature(value, add = false)
{
	if (!history_undo && !history_redo)
	{
		if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
		{
			tl_value_set_start(action_env_weather_temperature, true)
			tl_value_set(e_value.ENV_WEATHER_TEMPERATURE, value, add)
			tl_value_set_done()
			return 0
		}
		history_set_var(action_env_weather_temperature, env_weather_temperature, weather_number(env_weather_temperature * add + value, 20, -50, 50), true)
	}
	env_weather_temperature = weather_number(env_weather_temperature * add + value, 20, -50, 50)
	env_weather_climate = weather_climate()
	render_samples = -1
	view_changed()
}

// Project-level weather renderer controls; modes and intensity retain their
// existing animatable Environment channels.
function action_env_weather_native(enabled)
{
    if (!history_undo && !history_redo)
        history_set_var(action_env_weather_native,env_weather_native,enabled,false)
    env_weather_native = enabled
    app_update_animate()
    render_samples = -1
    view_changed()
}

function action_env_weather_speed(val, add = false)
{
    var nextval = weather_number(env_weather_speed*add + val/100,1,0.1,4);
    if (!history_undo && !history_redo)
        history_set_var(action_env_weather_speed,env_weather_speed,nextval,true)
    else
        nextval = weather_number(val,1,0.1,4)
    env_weather_speed = nextval
    render_samples = -1
    view_changed()
}

function action_env_weather_brightness(val, add = false)
{
    var nextval = weather_number(env_weather_brightness*add + val/100,1,0,2);
    if (!history_undo && !history_redo)
        history_set_var(action_env_weather_brightness,env_weather_brightness,nextval,true)
    else
        nextval = weather_number(val,1,0,2)
    env_weather_brightness = nextval
    render_samples = -1
    view_changed()
}

function action_env_weather_size(val, add = false)
{
    var nextval = weather_number(env_weather_size*add + val/100,1,0.1,4);
    if (!history_undo && !history_redo)
        history_set_var(action_env_weather_size,env_weather_size,nextval,true)
    else
        nextval = weather_number(val,1,0.1,4)
    env_weather_size = nextval
    render_samples = -1
    view_changed()
}

function action_env_weather_area(val,add = false)
{
    var nextval = clamp(round(env_weather_area*add+val),3,7);
    if (!history_undo && !history_redo)
        history_set_var(action_env_weather_area,env_weather_area,nextval,true)
    else
        nextval = clamp(round(val),3,7)
    env_weather_area = nextval
    render_samples = -1
    view_changed()
}

function action_env_weather_settle(val,add = false)
{
    var nextval = weather_number(env_weather_settle*add+val,1.8,0,10);
    if (!history_undo && !history_redo)
        history_set_var(action_env_weather_settle,env_weather_settle,nextval,true)
    else
        nextval = weather_number(val,1.8,0,10)
    env_weather_settle = nextval
    render_samples = -1
    view_changed()
}

// Independent snow-only wind. These channels are sampled by Environment
// keyframes, including backwards seeks and the final renderer.
function action_env_snow_wind_mode(mode)
{
    mode = round(weather_number(mode,0,0,2))
    if (!history_undo && !history_redo)
    {
        if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
        {
            tl_value_set_start(action_env_snow_wind_mode,false)
            tl_value_set(e_value.ENV_SNOW_WIND_MODE,mode,false)
            tl_value_set_done()
            return 0
        }
        history_set_var(action_env_snow_wind_mode,env_snow_wind_mode,mode,false)
    }
    env_snow_wind_mode = mode
    render_samples = -1
    view_changed()
}

function action_env_snow_wind_direction(value,add = false)
{
    var next = mod_fix(weather_number(env_snow_wind_direction*add+value,0,-360000,360000),360);
    if (!history_undo && !history_redo)
    {
        if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
        {
            tl_value_set_start(action_env_snow_wind_direction,true)
            tl_value_set(e_value.ENV_SNOW_WIND_DIRECTION,next,false)
            tl_value_set_done()
            return 0
        }
        history_set_var(action_env_snow_wind_direction,env_snow_wind_direction,next,true)
    }
    env_snow_wind_direction = next
    render_samples = -1
    view_changed()
}

function action_env_snow_wind_speed(value,add = false)
{
    var next = weather_number(env_snow_wind_speed*add+value,12,0,64);
    if (!history_undo && !history_redo)
    {
        if (action_tl_select_single_type(e_tl_type.ENVIRONMENT))
        {
            tl_value_set_start(action_env_snow_wind_speed,true)
            tl_value_set(e_value.ENV_SNOW_WIND_SPEED,next,false)
            tl_value_set_done()
            return 0
        }
        history_set_var(action_env_snow_wind_speed,env_snow_wind_speed,next,true)
    }
    env_snow_wind_speed = next
    render_samples = -1
    view_changed()
}

function action_env_weather_roof_snow(enabled)
{
    if (!history_undo && !history_redo)
        history_set_var(action_env_weather_roof_snow,env_weather_roof_snow,enabled,false)
    env_weather_roof_snow = enabled
    render_samples = -1
    view_changed()
}
