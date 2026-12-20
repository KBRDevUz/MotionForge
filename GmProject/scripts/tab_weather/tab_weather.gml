function tab_weather()
{
	// Toggle independent weather layers; Clear resets all selected modes.
	// Keep the mode controls usable in narrow docked panels
	tab_control_togglebutton()
	togglebutton_add("environment/weather/clear", null, "clear", env_weather = "clear", action_env_weather)
	togglebutton_add("environment/weather/rain", null, "rain", weather_mode_contains(env_weather, "rain"), action_env_weather)
	togglebutton_add("environment/weather/snow", null, "snow", weather_mode_contains(env_weather, "snow"), action_env_weather)
	draw_togglebutton("environment/weather", dx, dy, true, true, "environment/weather_tip")
	tab_next()

	tab_control_togglebutton()
	togglebutton_add("environment/weather/hail", null, "hail", weather_mode_contains(env_weather, "hail"), action_env_weather)
	togglebutton_add("environment/weather/storm", null, "storm", weather_mode_contains(env_weather, "storm"), action_env_weather)
	draw_togglebutton("environment/weather_extended", dx, dy)
	tab_next()

	tab_control_togglebutton()
	togglebutton_add("environment/weather/drizzle", null, "drizzle", weather_mode_contains(env_weather, "drizzle"), action_env_weather)
	togglebutton_add("environment/weather/downpour", null, "downpour", weather_mode_contains(env_weather, "downpour"), action_env_weather)
	draw_togglebutton("environment/weather_rain_variants", dx, dy)
	tab_next()

	tab_control_togglebutton()
	togglebutton_add("environment/weather/blizzard", null, "blizzard", weather_mode_contains(env_weather, "blizzard"), action_env_weather)
	togglebutton_add("environment/weather/overcast", null, "overcast", weather_mode_contains(env_weather, "overcast"), action_env_weather)
	draw_togglebutton("environment/weather_sky_variants", dx, dy)
	tab_next()

	// Fog and mist are weather presets with no precipitation particles.
	tab_control_togglebutton()
	togglebutton_add("environment/weather/mist", null, "mist", weather_mode_contains(env_weather, "mist"), action_env_weather)
	togglebutton_add("environment/weather/fog", null, "fog", weather_mode_contains(env_weather, "fog"), action_env_weather)
	draw_togglebutton("environment/weather_atmosphere_variants", dx, dy)
	tab_next()

	if (env_weather != "clear")
	{
		if (weather_has_precipitation(env_weather))
		{
			tab_control_togglebutton()
			togglebutton_add("environment/weather_density/low", null, 0, env_weather_density = 0, action_env_weather_density)
			togglebutton_add("environment/weather_density/medium", null, 1, env_weather_density = 1, action_env_weather_density)
			togglebutton_add("environment/weather_density/high", null, 2, env_weather_density = 2, action_env_weather_density)
			draw_togglebutton("environment/weather_density", dx, dy)
			tab_next()
		}

		tab_control_dragger()
		draw_dragger("environment/weather_intensity", dx, dy, dragger_width, env_weather_intensity * 100, 0.1, 0, 100, 100, 1, tab.environment.tbx_weather_intensity, action_env_weather_intensity)
		tab_next()

		if (weather_has_precipitation(env_weather))
		{
			draw_environment_number("environment/weather_speed", icons.CLOCK, env_weather_speed * 100, 0.1, 10, 400, 100, 1, tab.environment.tbx_weather_speed, action_env_weather_speed)
			draw_environment_number("environment/weather_brightness", icons.TEXTURE, env_weather_brightness * 100, 0.1, 0, 200, 100, 1, tab.environment.tbx_weather_brightness, action_env_weather_brightness)
			draw_environment_number("environment/weather_size", icons.TEXTURE, env_weather_size * 100, 0.1, 10, 400, 100, 1, tab.environment.tbx_weather_size, action_env_weather_size)
			draw_environment_number("environment/weather_area", icons.TEXTURE, env_weather_area, 0.1, 3, 7, 5, 1, tab.environment.tbx_weather_area, action_env_weather_area)
			draw_environment_number("environment/weather_settle", icons.CLOCK, env_weather_settle, 0.1, 0, 10, 1.8, 0.1, tab.environment.tbx_weather_settle, action_env_weather_settle)
			tab_control_dragger()
			draw_dragger("environment/weather_gust", dx, dy, dragger_width, env_weather_gust * 100, 0.1, 0, 300, 0, 1, tab.environment.tbx_weather_gust, action_env_weather_gust, null, true, false, "environment/weather_gust_tip")
			tab_next()

			tab_control_dragger()
			draw_dragger("environment/weather_seed", dx, dy, dragger_width, env_weather_seed, 0.1, 0, 65535, 0, 1, tab.environment.tbx_weather_seed, action_env_weather_seed)
			tab_next()
		}
	}

	if (weather_mode_contains(env_weather,"snow") || weather_mode_contains(env_weather,"blizzard"))
	{
		tab_control_togglebutton()
		togglebutton_add("environment/snow_wind/scene",null,0,env_snow_wind_mode = 0,action_env_snow_wind_mode)
		togglebutton_add("environment/snow_wind/custom",null,1,env_snow_wind_mode = 1,action_env_snow_wind_mode)
		togglebutton_add("environment/snow_wind/calm",null,2,env_snow_wind_mode = 2,action_env_snow_wind_mode)
		draw_togglebutton("environment/snow_wind",dx,dy,true,true,"environment/snow_wind_tip")
		tab_next()
		if (env_snow_wind_mode = 1)
		{
			tab_control_togglebutton()
			togglebutton_add("environment/snow_wind/x_positive",null,0,env_snow_wind_direction = 0,action_env_snow_wind_direction)
			togglebutton_add("environment/snow_wind/y_negative",null,90,env_snow_wind_direction = 90,action_env_snow_wind_direction)
			togglebutton_add("environment/snow_wind/x_negative",null,180,env_snow_wind_direction = 180,action_env_snow_wind_direction)
			togglebutton_add("environment/snow_wind/y_positive",null,270,env_snow_wind_direction = 270,action_env_snow_wind_direction)
			draw_togglebutton("environment/snow_wind_direction",dx,dy)
			tab_next()
			tab_control_dragger()
			draw_dragger("environment/snow_wind_direction",dx,dy,dragger_width,env_snow_wind_direction,.5,0,360,0,1,tab.environment.tbx_snow_wind_direction,action_env_snow_wind_direction)
			tab_next()
			tab_control_dragger()
			draw_dragger("environment/snow_wind_speed",dx,dy,dragger_width,env_snow_wind_speed,.1,0,64,12,.1,tab.environment.tbx_snow_wind_speed,action_env_snow_wind_speed)
			tab_next()
		}
	}

	if (weather_mode_contains(env_weather, "storm"))
	{
		tab_control_dragger()
		draw_dragger("environment/weather_lightning", dx, dy, dragger_width, env_weather_lightning * 100, 0.1, 0, 200, 100, 1, tab.environment.tbx_weather_lightning, action_env_weather_lightning)
		tab_next()

		tab_control_dragger()
		draw_dragger("environment/weather_lightning_interval", dx, dy, dragger_width, env_weather_lightning_interval, 0.05, 2, 120, 8, 0.1, tab.environment.tbx_weather_lightning_interval, action_env_weather_lightning_interval)
		tab_next()
	}

	tab_control_dragger()
	draw_dragger("environment/weather_temperature", dx, dy, dragger_width, env_weather_temperature, 0.1, -50, 50, 20, 0.1, tab.environment.tbx_weather_temperature, action_env_weather_temperature, null, true, false, "environment/weather_temperature_tip")
	tab_next()

	tab_control_togglebutton()
	togglebutton_add("environment/weather_roof_snow/off", null, false, !env_weather_roof_snow, action_env_weather_roof_snow)
	togglebutton_add("environment/weather_roof_snow/on", null, true, env_weather_roof_snow, action_env_weather_roof_snow)
	draw_togglebutton("environment/weather_roof_snow", dx, dy)
	tab_next()

	// Cover remains editable even without the default ground plane: scenery
	// roofs and imported mesh surfaces can still accumulate snow.
	if (env_ground_show || env_weather_roof_snow)
	{
		tab_control_dragger()
		draw_dragger("environment/weather_snow", dx, dy, dragger_width, env_weather_snow * 100, 0.1, 0, 100, 0, 1, tab.environment.tbx_weather_snow, action_env_weather_snow, null, true, false, "environment/weather_surface_tip")
		tab_next()

		tab_control_dragger()
		draw_dragger("environment/weather_snow_rate", dx, dy, dragger_width, env_weather_snow_rate * 100, 0.1, 0, 100, 0, 1, tab.environment.tbx_weather_snow_rate, action_env_weather_snow_rate, null, true, false, "environment/weather_snow_buildup_tip")
		tab_next()
		if (env_weather_snow_rate > 0)
		{
			tab_control_dragger()
			draw_dragger("environment/weather_snow_start", dx, dy, dragger_width, env_weather_snow_start, 0.05, 0, 3600, 0, 0.1, tab.environment.tbx_weather_snow_start, action_env_weather_snow_start)
			tab_next()
		}

	}
	if (env_ground_show)
	{
		tab_control_dragger()
		draw_dragger("environment/weather_wetness", dx, dy, dragger_width, env_weather_wetness * 100, 0.1, 0, 100, 0, 1, tab.environment.tbx_weather_wetness, action_env_weather_wetness, null, true, false, "environment/weather_surface_tip")
		tab_next()
	}
}
