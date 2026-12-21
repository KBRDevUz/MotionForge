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
	env_weather_native = false
	env_weather_speed = 1
	env_weather_brightness = 1
	env_weather_size = 1
	env_weather_area = 5
	env_snow_wind_mode = 0
	env_snow_wind_direction = 0
	env_snow_wind_speed = 12
	env_weather_settle = 1.8
	env_weather_roof_snow = true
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
	env_snow_wind_mode = round(weather_number(envobj.value[e_value.ENV_SNOW_WIND_MODE],0,0,2))
	env_snow_wind_direction = mod_fix(weather_number(envobj.value[e_value.ENV_SNOW_WIND_DIRECTION],0,-360000,360000),360)
	env_snow_wind_speed = weather_number(envobj.value[e_value.ENV_SNOW_WIND_SPEED],12,0,64)
}

// The native weather mesh is regenerated from absolute timeline time once
// per render owner, after the scene's real meshes have been recorded.
function weather_render_startup() { render_weather_vbuffer = null; }
function weather_render_clear_frame()
{
    if (render_weather_vbuffer != null)
        vbuffer_destroy(render_weather_vbuffer)
    render_weather_vbuffer = null
    render_weather_key = ""
}
function weather_render_free() { weather_render_clear_frame(); }

// Nonlinear integer mixing. Unlike a linear hash of sequential IDs this
// produces independent phase, offsets, lifetime and spread for each cell.
function weather_cell_random(seed, cx, cy, lane, epoch, channel)
{
    var n = mod_fix(seed + cx * 73856093 + cy * 19349663 + lane * 83492791 + epoch * 104729 + channel * 49999, 16777213);
    n = mod_fix(n * n + 104729, 16777213)
    n = mod_fix(n * n + 130363, 16777213)
    return n / 16777213
}

function weather_flake_quad(px, py, pz, radius, height, angle)
{
    var dx = cos(angle) * radius, dy = sin(angle) * radius;
    vbuffer_add_triangle_real(px-dx,py-dy,pz, px+dx,py+dy,pz, px+dx,py+dy,pz+height, 0,0,1,0,1,1)
    vbuffer_add_triangle_real(px-dx,py-dy,pz, px+dx,py+dy,pz+height, px-dx,py-dy,pz+height, 0,0,1,1,0,1)
}

// Exactly one two-triangle square per airborne snowflake. The basis faces
// the current render camera and stays orthonormal near vertical views.
// Settled flakes lie on the ground plane instead of standing like paper cards.
function weather_snow_quad(pos, radius, settled, angle)
{
    var right, up;
    if (settled)
    {
        right = vec3(cos(angle),sin(angle),0)
        up = vec3(-sin(angle),cos(angle),0)
        pos = vec3_add(pos,vec3(0,0,0.04))
    }
    else
    {
        var facing = vec3_sub(cam_from,pos);
        if (vec3_length(facing) < 0.0001)
            facing = vec3(0,1,0)
        facing = vec3_normalize(facing)
        right = vec3_cross(vec3(0,0,1),facing)
        if (vec3_length(right) < 0.0001)
            right = vec3_cross(vec3(0,1,0),facing)
        right = vec3_normalize(right)
        up = vec3_cross(facing,right)
    }
    right = vec3_mul(right,radius)
    up = vec3_mul(up,radius)
    var a = vec3_sub(vec3_sub(pos,right),up), b = vec3_sub(vec3_add(pos,right),up);
    var c = vec3_add(vec3_add(pos,right),up), d = vec3_add(vec3_sub(pos,right),up);
    vbuffer_add_triangle_real(a[X],a[Y],a[Z],b[X],b[Y],b[Z],c[X],c[Y],c[Z],0,0,1,0,1,1)
    vbuffer_add_triangle_real(a[X],a[Y],a[Z],c[X],c[Y],c[Z],d[X],d[Y],d[Z],0,0,1,1,0,1)
}

// Rain streaks follow the actual fall direction, so wind visibly slants rain.
function weather_rain_streak(pos,direction,radius,length)
{
    var viewdir = vec3_sub(cam_from,pos);
    var side = vec3_cross(direction,viewdir);
    if (vec3_length(side) < .0001) side = vec3_cross(direction,vec3(0,1,0))
    if (vec3_length(side) < .0001) side = vec3(1,0,0)
    side = vec3_mul(vec3_normalize(side),radius)
    var tail = vec3_sub(pos,vec3_mul(direction,length));
    var a = vec3_sub(pos,side), b = vec3_add(pos,side), c = vec3_add(tail,side), d = vec3_sub(tail,side);
    vbuffer_add_triangle_real(a[X],a[Y],a[Z],b[X],b[Y],b[Z],c[X],c[Y],c[Z],0,0,1,0,1,1)
    vbuffer_add_triangle_real(a[X],a[Y],a[Z],c[X],c[Y],c[Z],d[X],d[Y],d[Z],0,0,1,1,0,1)
}
// A bounded, time-resolved impact burst. Not a puddle simulation.
function weather_rain_impact(pos,normal,radius,age,angle)
{
    var tangent = vec3_cross(normal,vec3(0,0,1));
    if (vec3_length(tangent) < .0001) tangent = vec3(1,0,0)
    tangent = vec3_normalize(tangent)
    var bitangent = vec3_cross(normal,tangent), lift = max(0,age*26-130*age*age);
    var base = vec3_add(pos,vec3_mul(normal,.04));
    for (var i = 0; i < 4; i++)
    {
        var a = angle+i*pi*.5, radial = vec3_add(vec3_mul(tangent,cos(a)),vec3_mul(bitangent,sin(a)));
        var center = vec3_add(base,vec3_add(vec3_mul(radial,age*24),vec3_mul(normal,lift)));
        var tip = vec3_add(center,vec3_mul(radial,radius));
        var left = vec3_add(center,vec3_mul(normal,radius*.7));
        vbuffer_add_triangle_real(center[X],center[Y],center[Z],tip[X],tip[Y],tip[Z],left[X],left[Y],left[Z],0,0,1,0,1,1)
    }
}

// Build a shallow three-dimensional cover with a sloped cap and bevel-like
// sides. Heights come from the actual scene, not a single flat billboard.
function weather_snow_cover_mesh(px,py,radius,heights,depth)
{
    var ring = [[-1,-1],[0,-1],[1,-1],[1,0],[1,1],[0,1],[-1,1],[-1,0]], top = [], bottom = [];
    for (var i = 0; i < 8; i++)
    {
        var x = px+ring[i][0]*radius, y = py+ring[i][1]*radius, z = heights[i+1]+.025;
        array_push(bottom,[x,y,z])
        array_push(top,[x,y,z+depth*.55])
    }
    var center = heights[0]+.025+depth;
    for (var i = 0; i < 8; i++)
    {
        var next = (i+1) mod 8, a = top[i], b = top[next], c = bottom[i], d = bottom[next];
        vbuffer_add_triangle_real(px,py,center,a[0],a[1],a[2],b[0],b[1],b[2],.5,.5,0,0,1,0)
        vbuffer_add_triangle_real(c[0],c[1],c[2],d[0],d[1],d[2],b[0],b[1],b[2],0,0,1,0,1,1)
        vbuffer_add_triangle_real(c[0],c[1],c[2],b[0],b[1],b[2],a[0],a[1],a[2],0,0,1,1,0,1)
    }
}

// Fixed world cells instead of a camera-attached repeated grid. Each flake
// has an independent birth phase and randomized origin on each cycle.
// The full wind-slanted fall is intersected against the scene mesh before
// drawing; settled snow is held at the first hit, never below the roof.
function weather_render_prepare()
{
    if (render_weather_key != "")
        return 0
    render_weather_key = "ready"
    if (!render_weather_enabled || !render_particles || (!weather_has_precipitation(app.env_weather) && !(app.env_weather_roof_snow && weather_ground_snow() > 0)))
        return 0
    var seconds = weather_seconds(), seed = app.env_weather_seed;
    var cell = 48, extent = clamp(round(app.env_weather_area),3,7), baseX = floor(cam_from[X] / cell), baseY = floor(cam_from[Y] / cell);
    var snow = weather_mode_contains(app.env_weather,"snow") || weather_mode_contains(app.env_weather,"blizzard");
    var rain = weather_rain_mode(app.env_weather), hail = weather_mode_contains(app.env_weather,"hail");
    var lanes = [1,3,7];
    var density = lanes[clamp(round(app.env_weather_density),0,2)], intensity = app.env_weather_intensity;
    var speed = app.env_weather_speed, size = app.env_weather_size;
    // Keep the vertical emission domain independent of the camera. A dolly
    // or crane must not reset the particle cycle or move their spawn plane.
    // Snap the bounds with a substantial margin to avoid following small
    // movements of actors. Very tall moving geometry can expand the domain.
    var bounds = render_world_get_bounds();
    var top = max(256, ceil((bounds[1][Z]+96)/128)*128);
    var low = app.env_ground_show ? weather_ground_height() : min(-192,floor((bounds[0][Z]-96)/128)*128);
    var span = max(48, top - low);
    var wind = app.env_wind && app.setting_wind_enable ? clamp(app.env_wind_directional_strength * 6,0,64) : 0;
    var variants = [rain, snow, hail];
    // Bound total drift to the simulation field, then include the upstream
    // birth cells. Without this padding fast sideways snow leaves empty bands.
    var maxdrift = cell*(extent+2);
    var emitted = 0;
    vbuffer_start()
    for (var family = 0; family < 3; family++)
    {
        if (!variants[family])
            continue
        var windspeed = wind, heading = app.env_wind_direction;
        if (family == 1)
        {
            if (app.env_snow_wind_mode == 1)
            {
                windspeed = app.env_snow_wind_speed
                heading = app.env_snow_wind_direction
            }
            else if (app.env_snow_wind_mode == 2)
                windspeed = 0
        }
        var wx = lengthdir_x(windspeed,heading), wy = lengthdir_y(windspeed,heading);
        var ux = lengthdir_x(1,heading), uy = lengthdir_y(1,heading);
        // Conservative upper bound includes the per-cell rate and gust
        // ranges. Only extend in the upstream direction.
        var maxfall = span / max(1,(family == 1 ? 24 : (family == 2 ? 100 : 150))*speed*.75);
        var reach = min(maxdrift,windspeed*maxfall*1.5*(1+app.env_weather_gust));
        var padx = ceil(abs(ux)*reach/cell), pady = ceil(abs(uy)*reach/cell);
        for (var x = -extent-(wx > 0 ? padx : 0); x <= extent+(wx < 0 ? padx : 0); x++)
        for (var y = -extent-(wy > 0 ? pady : 0); y <= extent+(wy < 0 ? pady : 0); y++)
        for (var lane = 0; lane < density; lane++)
        {
            var cx = baseX+x, cy = baseY+y, index = lane + family*16;
            if (weather_cell_random(seed,cx,cy,index,0,1) >= intensity)
                continue
            var rate = (family == 1 ? 24 : (family == 2 ? 100 : 150)) * speed;
            rate *= 0.75 + weather_cell_random(seed,cx,cy,index,0,2)*0.5
            var fall = span / max(1,rate);
            var linger = family == 1 ? app.env_weather_settle : (family == 0 ? .18 : .32);
            var period = fall + linger;
            var clock = seconds + weather_cell_random(seed,cx,cy,index,0,3)*period;
            var cycle = floor(clock/period), age = mod_fix(clock,period);
            var px = (cx + weather_cell_random(seed,cx,cy,index,cycle,4))*cell;
            var py = (cy + weather_cell_random(seed,cx,cy,index,cycle,5))*cell;
            var drift = 0.5 + weather_cell_random(seed,cx,cy,index,cycle,6);
            var origin = vec3(px,py,top);
            var gust = weather_wind_strength(seconds-age, app.env_wind_speed, app.env_weather_gust, seed+index);
            var lateral = min(maxdrift,windspeed*fall*drift*gust);
            var delta = vec3(ux*lateral,uy*lateral,-span);
            // Reject trajectories whose entire fall/settle path is outside
            // the current field before doing the expensive real scene raycast.
            var edge = cell*(extent+1), phase = min(1,age/fall);
            var endx = px+delta[X]*phase, endy = py+delta[Y]*phase;
            if (min(px,endx) > (baseX+1)*cell+edge || max(px,endx) < baseX*cell-edge ||
                min(py,endy) > (baseY+1)*cell+edge || max(py,endy) < baseY*cell-edge)
                continue
            var distance = vec3_length(delta), direction = vec3_normalize(delta);
            var radius = size*(family == 1 ? 0.38 : (family == 2 ? 0.32 : 0.12)) * (0.65 + weather_cell_random(seed,cx,cy,index,cycle,7));
            // The detailed native raycast returns the first hit and actual surface normal.
            var collision = is_cpp() ? motionforge_weather_contact(render_world_bounds_owner,origin[X],origin[Y],origin[Z],direction[X],direction[Y],direction[Z],distance,radius) : [];
            var hit = array_length(collision) = 4 ? collision[0] : -1;
            var impacted = hit >= 0 || app.env_ground_show;
            var contact = hit >= 0 ? min(distance,hit) : distance;
            var normal = hit >= 0 ? vec3(collision[1],collision[2],collision[3]) : vec3(0,0,1);
            if (vec3_length(normal) < .001) normal = vec3(0,0,1)
            normal = vec3_normalize(normal)
            var travel = age/fall*distance, impactAge = age-contact/distance*fall;
            var collisionPoint = vec3_add(origin,vec3_mul(direction,contact));
            var pos = vec3_add(origin,vec3_mul(direction,min(travel,contact)));
            var angle = 2*pi*weather_cell_random(seed,cx,cy,index,cycle,8);
            if (travel >= contact)
            {
                if (!impacted || impactAge > linger)
                    continue
                if (family == 1)
                {
                    // Only retain a settled flake on upward-facing surfaces.
                    if (normal[Z] < .9) continue
                    pos = vec3_add(collisionPoint,vec3_mul(normal,.08))
                }
                else if (family == 0)
                {
                    weather_rain_impact(collisionPoint,normal,radius,impactAge,angle)
                    emitted++
                    continue
                }
                else
                {
                    // Hail rebounds away from the impact normal; use one
                    // ballistic hop and stop before intersecting the surface again.
                    var velocity = min(160,rate)*.28;
                    var bounce = max(0,velocity*impactAge-100*impactAge*impactAge);
                    if (bounce <= 0) continue
                    pos = vec3_add(collisionPoint,vec3_mul(normal,bounce+radius))
                }
            }
            if (pos[X] > (baseX+1)*cell+edge || pos[X] < baseX*cell-edge ||
                pos[Y] > (baseY+1)*cell+edge || pos[Y] < baseY*cell-edge)
                continue
            if (family == 1)
                weather_snow_quad(pos,radius,travel >= contact,angle)
            else if (family == 0)
                weather_rain_streak(pos,direction,radius,radius*12)
            else
            {
                var headingToView = point_direction(pos[X],pos[Y],cam_from[X],cam_from[Y]);
                weather_flake_quad(pos[X],pos[Y],pos[Z],radius,radius*2,degtorad(90-headingToView))
            }
            emitted++
        }
    }
    // Persistent visible cover is derived from the same climate calculation
    // for forward playback, seeking, and final export. Probe only exposed
    // flat surfaces: never apply snow indiscriminately inside a house.
    var cover = app.env_weather_roof_snow ? weather_ground_snow() : 0;
    if (is_cpp() && cover > 0.002)
    {
        var patchcell = 32, patchrange = min(5,ceil(extent*cell/patchcell));
        var bx = floor(cam_from[X]/patchcell), by = floor(cam_from[Y]/patchcell);
        for (var ix = -patchrange; ix <= patchrange; ix++)
        for (var iy = -patchrange; iy <= patchrange; iy++)
        for (var sub = 0; sub < 4; sub++)
        {
            var cx = bx+ix, cy = by+iy;
            if (weather_cell_random(seed,cx,cy,sub,0,19) > cover)
                continue
            // Stable 16-unit regions, independent of particle birth and
            // camera movement. Test each patch edge against real geometry.
            var px = cx*patchcell + 8 + 16*(sub mod 2) + (weather_cell_random(seed,cx,cy,sub,0,20)-.5)*2;
            var py = cy*patchcell + 8 + 16*(sub div 2) + (weather_cell_random(seed,cx,cy,sub,0,21)-.5)*2;
            var radius = lerp(1.25,6.9,sqrt(cover));
            var heights = motionforge_weather_cover(render_world_bounds_owner,px,py,top,radius,span,app.env_ground_show,weather_ground_height());
            // Refine failed wide patches at their center so small roof ledges
            // can retain snow without bridging an unsupported edge.
            if (array_length(heights) != 9)
            {
                radius *= .43
                heights = motionforge_weather_cover(render_world_bounds_owner,px,py,top,radius,span,app.env_ground_show,weather_ground_height())
            }
            if (array_length(heights) != 9)
                continue
            var depth = min(radius*.35,block_size*.125*cover);
            weather_snow_cover_mesh(px,py,radius,heights,depth)
            emitted++
        }
    }
    var mesh = vbuffer_done();
    if (emitted > 0)
        render_weather_vbuffer = mesh
    else
        vbuffer_destroy(mesh)
}

function weather_render_precipitation()
{
    if (render_weather_vbuffer == null)
        return 0
    render_world_tl_reset()
    render_set_culling(false)
    render_set_texture(null, spr_shape)
    render_set_texture(null, 0, e_texture_channel.MATERIAL)
    render_set_texture(null, 0, e_texture_channel.NORMAL)
    var lum = clamp(app.env_weather_brightness,0,1);
    render_set_uniform_color(e_uniform.BLEND_COLOR,make_color_rgb(round(255*lum),round(255*lum),round(255*lum)),1)
    render_set_uniform(e_uniform.EMISSIVE,max(0,app.env_weather_brightness-1))
    vbuffer_render(render_weather_vbuffer)
    render_world_tl_reset()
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
	if (!env_weather_native) return 0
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
	return app.env_weather_roof_snow ? 0 : block_size * 0.125 * weather_ground_snow()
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
	tbx_weather_speed = new_textbox_decimals()
	tbx_weather_speed.suffix = "%"
	tbx_weather_brightness = new_textbox_decimals()
	tbx_weather_brightness.suffix = "%"
	tbx_weather_size = new_textbox_decimals()
	tbx_weather_area = new_textbox_integer()
	tbx_snow_wind_direction = new_textbox_decimals()
	tbx_snow_wind_direction.suffix = "°"
	tbx_snow_wind_speed = new_textbox_decimals()
	tbx_snow_wind_speed.suffix = " u/s"
	tbx_weather_settle = new_textbox_decimals()
	tbx_weather_settle.suffix = " s"
	tbx_weather_size.suffix = "%"
	tbx_weather_temperature = new_textbox_decimals()
	tbx_weather_temperature.suffix = " °C"
}
