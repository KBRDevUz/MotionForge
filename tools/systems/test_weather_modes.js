// Execute production GML mode/appearance helpers with scalar engine primitives
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const root = path.resolve(__dirname, '../..');
const source = fs.readFileSync(path.join(root, 'GmProject/scripts/weather_state/weather_state.gml'), 'utf8');

function extract(name) {
  const start = source.indexOf('function ' + name + '(');
  assert.ok(start >= 0, name + ' must exist in production');
  let end = source.indexOf('{', start) + 1, depth = 1;
  while (depth && end < source.length) {
    depth += Number(source[end] === '{') - Number(source[end] === '}');
    end++;
  }
  assert.equal(depth, 0);
  // These helpers only use GML's single-equals comparison with mode strings
  return source.slice(start, end).replace(/\bmode = ("[^"]*")/g, 'mode == $1');
}

const context = vm.createContext({
  is_real: value => typeof value === 'number', is_string: value => typeof value === 'string',
  string_pos: (needle, haystack) => haystack.indexOf(needle) + 1,
  string_split_escaped: (value, sep) => value.split(sep), array_length: value => value.length,
  abs: Math.abs,
  sin: Math.sin, degtorad: degrees => degrees * Math.PI / 180, cos: Math.cos, floor: Math.floor, pi: Math.PI, min: Math.min, max: Math.max,
  mod_fix: (value, bound) => ((value % bound) + bound) % bound,
  clamp: (value, lo, hi) => Math.max(lo, Math.min(hi, value)),
  render_weather_enabled: true, render_background: true,
  app: {env_weather: 'storm', env_weather_intensity: 1},
});
for (const name of ['weather_number', 'weather_hash', 'weather_mode_contains', 'weather_family', 'weather_mode_valid',
  'weather_mode', 'weather_toggle_mode', 'weather_has_precipitation', 'weather_rain_mode',
  'weather_cloud_amount', 'weather_rainbow_strength', 'weather_cloud_scale', 'weather_fog_haze', 'weather_effective_temperature', 'weather_climate_step', 'weather_water_level'])
  vm.runInContext(extract(name), context, {filename: name + '.gml'});

const modes = ['clear', 'rain', 'snow', 'hail', 'storm', 'drizzle', 'downpour', 'blizzard', 'overcast', 'mist', 'fog'];
for (const mode of modes) {
  assert.equal(context.weather_mode(mode), mode);
  for (const intensity of [-1, 0, 0.25, 0.75, 1, 2, NaN]) {
    const cover = context.weather_cloud_amount(mode, intensity);
    assert.ok(Number.isFinite(cover) && cover >= 0 && cover <= 1);
  }
  assert.equal(context.weather_cloud_amount(mode, 0), 0);
}
assert.equal(context.weather_mode('unsupported-mode'), 'clear');
assert.equal(context.weather_mode(null), 'clear');
assert.equal(context.weather_mode('rain+snow'), 'rain+snow');
assert.equal(context.weather_toggle_mode('rain', 'snow'), 'rain+snow');
assert.equal(context.weather_toggle_mode('rain+snow', 'rain'), 'snow');
assert.equal(context.weather_toggle_mode('rain+snow', 'downpour'), 'snow+downpour');
assert.equal(context.weather_toggle_mode('rain+snow', 'clear'), 'clear');
assert.equal(context.weather_has_precipitation('fog'), false);
assert.equal(context.weather_has_precipitation('rain+fog'), true);
assert.equal(context.weather_rain_mode('snow+rain'), true);
assert.ok(context.weather_cloud_amount('rain+snow', 1) > context.weather_cloud_amount('rain', 1));
assert.equal(context.weather_cloud_amount('clear', 1), 0);
assert.ok(context.weather_cloud_amount('storm', 1) > context.weather_cloud_amount('rain', 1));
assert.ok(context.weather_cloud_amount('blizzard', 1) > context.weather_cloud_amount('snow', 1));
for (const mode of ['rain', 'storm', 'drizzle', 'downpour']) assert.equal(context.weather_rain_mode(mode), true);
for (const mode of ['snow', 'hail', 'blizzard', 'overcast', 'mist', 'fog', 'clear']) assert.equal(context.weather_rain_mode(mode), false);
assert.equal(context.weather_cloud_scale(), 2.5);
assert.ok(context.weather_cloud_amount('fog', 1) > context.weather_cloud_amount('mist', 1));
assert.ok(context.weather_fog_haze('fog', 1, 0, 0, 3, 1) > context.weather_fog_haze('mist', 1, 0, 0, 3, 1));
assert.equal(context.weather_fog_haze('fog', 0, 0, 0, 3, 1), 0);
assert.equal(context.weather_fog_haze('mist', 0, 0, 0, 3, 1), 0);
context.render_background = false;
assert.equal(context.weather_cloud_scale(), 1);
context.render_background = true;
context.render_weather_enabled = false;
assert.equal(context.weather_cloud_scale(), 1);

// Fog uses the existing authored Fog toggle and moisture. Dry clear air stays clear,
// and greater wind disperses the near-ground layer without random frame history.
for (const seconds of [0, 0.1, 18.1, 151.75, 7200]) {
  assert.equal(context.weather_fog_haze('clear', 1, 0, 0, seconds, 13), 0);
  const damp = context.weather_fog_haze('clear', 1, 0.9, 0, seconds, 13);
  const rain = context.weather_fog_haze('rain', 1, 0.9, 0, seconds, 13);
  const storm = context.weather_fog_haze('storm', 1, 0.9, 0, seconds, 13);
  assert.ok(damp > 0 && rain > damp && storm >= rain);
  const dispersed = context.weather_fog_haze('storm', 1, 0.9, 10, seconds, 13);
  assert.ok(dispersed > 0 && dispersed < storm);
  assert.equal(storm, context.weather_fog_haze('storm', 1, 0.9, 0, seconds, 13));
}
for (const mode of modes) {
  for (const intensity of [0, 0.5, 1, NaN]) {
    const haze = context.weather_fog_haze(mode, intensity, 1, 4, 19, 0);
    assert.ok(Number.isFinite(haze) && haze >= 0 && haze <= 0.9);
  }
}

// The derived atmosphere must respect custom authored fog colors, including
// the object/Realistic pass, and keep fog weather purely a render-time effect.
assert.ok(source.includes('!env_fog_color_custom') &&
          source.includes('!env_fog_custom_object_color') &&
          source.includes('fogtint = merge_color('),
          'fog/mist coloring must preserve custom fog colors and night tint');

const enums = fs.readFileSync(path.join(root, 'GmProject/scripts/enums/enums.gml'), 'utf8');
assert.ok(enums.indexOf('ENV_WEATHER_SNOW_RATE,') > enums.indexOf('CAM_FX_SHAKE_SEED,'), 'new serialized channels must be appended');
const cloud = fs.readFileSync(path.join(root, 'GmProject/scripts/env_sky_update/env_sky_update.gml'), 'utf8');
assert.ok(cloud.includes('render_weather_enabled && render_background'), 'cloud appearance must follow render inclusion');
assert.ok(cloud.includes('cloudlayers = 1 + floor(cloudweather * 3)'), 'overcast geometry remains bounded to four layers');
assert.ok(cloud.includes('clouddrift = airflow * windtime') && cloud.includes('weather_wind_time(') && cloud.includes('cloudweather > 0') &&
          cloud.includes('lengthdir_x(clouddrift') && cloud.includes('lengthdir_y(clouddrift'),
          'cloud motion must follow authored wind direction and frame-time gust integral');
assert.ok(cloud.includes('size * 8'), 'cloud layer draw-count bound must resist tiny tiles');
const weather = fs.readFileSync(path.join(root, 'GmProject/scripts/render_weather/render_weather.gml'), 'utf8');
assert.ok(weather.includes('weather_wind_shear(') && weather.includes('setting_wind_enable') &&
          weather.includes('max(1, fallSpeed)'), 'precipitation must obey wind toggle and variable fall speed');
assert.ok(weather.includes('weather_has_precipitation(env_weather)') &&
          weather.includes('modeindex < array_length(modes)'),
          'fog and mist must not create precipitation geometry, while selected precipitation layers render together');
// Native precipitation bridge: the normal spawner and environment share the
// object initializer, native preset atlas, sprite renderer and destruction path.
// These are source-wiring checks, not a substitute for GPU / editor validation.
const nativeSpawn = fs.readFileSync(path.join(root, 'GmProject/scripts/particle_spawner_spawn/particle_spawner_spawn.gml'), 'utf8');
const nativeDestroy = fs.readFileSync(path.join(root, 'GmProject/scripts/particle_event_destroy/particle_event_destroy.gml'), 'utf8');
const nativeRender = fs.readFileSync(path.join(root, 'GmProject/scripts/render_world_particle/render_world_particle.gml'), 'utf8');
for (const preset of ['Rain', 'Snow']) {
  const data = JSON.parse(fs.readFileSync(path.join(root, 'GmProject/datafiles/Particles/Weather', preset + '.miparticles'), 'utf8'));
  assert.equal(data.particles.types[0].temp_type, 'template');
  assert.ok(data.particles.types[0].sprite_template);
  assert.ok(weather.includes('weather_particle_type("' + preset + '")'));
}
assert.ok(nativeSpawn.includes('particle_create_native(id, type, spawn_currentstep)'));
assert.ok(source.includes('particle_create_native(app, ptype,') && source.includes('ptype_update_sprite_vbuffers()'));
assert.ok(source.includes('ds_map_destroy(root)') && source.includes('weather_render_clear_frame()'));
assert.ok(weather.includes('weather_particle_emit(ptype,') && weather.includes('render_world_particle()'));
assert.ok(nativeDestroy.includes('ds_list_delete_value(render_weather_particle_list, id)'));
assert.ok(nativeRender.includes('weather_sprite_scale') && nativeRender.includes('weather_ground_particle'));
const menu = fs.readFileSync(path.join(root, 'GmProject/scripts/tab_weather/tab_weather.gml'), 'utf8');
assert.ok(menu.includes('environment/weather/mist') && menu.includes('environment/weather/fog'),
          'mist and fog must be selectable from Environment weather controls');
const shaders = fs.readFileSync(path.join(root, 'GmProject/scripts/shader_use/shader_use.gml'), 'utf8');
const fallback = fs.readFileSync(path.join(root, 'GmProject/scripts/shader_high_fog_fallback_set/shader_high_fog_fallback_set.gml'), 'utf8');
assert.ok(shaders.includes('weather_fog_haze(') && shaders.includes('app.env_fog_show') &&
          fallback.includes('weather_fog_haze('), 'weather-driven haze must be applied in normal and high-fog paths');
assert.ok(shaders.includes('weather_wind_strength(weather_seconds()') &&
          shaders.includes('WIND_STRENGTH, app.env_wind_strength * app.setting_wind_enable * windgust') &&
          shaders.includes('lengthdir_x(1, app.env_wind_direction)') &&
          shaders.includes('lengthdir_y(1, app.env_wind_direction)'),
          'shader wind and precipitation must share gust timing and world-space direction');
for (const renderer of ['render_world_sky_clouds', 'render_world_sky_clouds_fast']) {
  const code = fs.readFileSync(path.join(root, 'GmProject/scripts', renderer, renderer + '.gml'), 'utf8');
  const draws = code.split('\n').filter(line => line.includes('vbuffer_render(env_sky_clouds_vbuffer,'));
  assert.ok(draws.length > 0 && draws.every(line => line.includes('weather_cloud_scale()')), 'color and depth cloud geometry must agree');
}
console.log('PASS: all eleven weather modes, dry/clear fallback, fog/mist presets, deterministic wind-dispersed haze, cloud advection and shader fog integration');

// Real production climate-step functions: no dependency on playback order.
const climate = context.weather_climate_step;
let snowy = climate([0, 0, 0, 20], 'snow', 1, 20, 0, 0, 0, 120);
assert.ok(snowy[0] > 0 && snowy[3] < 0);
let colder = climate(snowy, 'clear', 0, -5, 0, 0, 120, 600);
assert.equal(colder[0], snowy[0], 'cold weather retains deposited snow');
let summer = climate(colder, 'clear', 0, 30, 0, 0, 600, 1200);
assert.equal(summer[0], 0, 'summer clears snow');
let rainy = climate([0, 0, 0, 20], 'rain', 1, 20, 0, 0, 0, 60);
assert.ok(rainy[1] > 0);
let deeper = climate(rainy, 'storm', 1, 20, 0, 0, 60, 180);
assert.ok(deeper[1] > rainy[1]);
assert.equal(context.weather_water_level(0), 7);
assert.ok(context.weather_water_level(deeper[1]) < context.weather_water_level(rainy[1]));
let frozen = climate(deeper, 'clear', 0, -10, 0, 0, 180, 360);
assert.ok(frozen[2] > 0);
let melted = climate(frozen, 'clear', 0, 30, 0, 0, 360, 1200);
assert.equal(melted[2], 0);
assert.equal(melted[1], 0);
assert.deepEqual(climate([0, 0, 0, 20], 'snow', 1, 20, 0, 0, 0, 120), snowy);
console.log('Climate accumulation, freeze/thaw, water-level and drying tests passed');

const rainbow = context.weather_rainbow_strength;
assert.equal(rainbow('rain', 0.5, 0.4, 0, -0.2), 0, 'no rainbow at night');
assert.equal(rainbow('rain', 0.5, 0.4, 0, 0.8), 0, 'sun too high for primary arc');
assert.equal(rainbow('clear', 1, 0, 0, 0.3), 0, 'no dry-weather rainbow');
assert.ok(rainbow('rain', 0.4, 0.2, 0, 0.3) > 0);
assert.ok(rainbow('clear', 1, 0.4, 0, 0.3) > 0, 'residual liquid moisture after rain');
assert.equal(rainbow('clear', 1, 0.4, 0.4, 0.3), 0, 'frozen moisture is not liquid');
assert.equal(rainbow('storm+fog', 1, 1, 0, 0.3), 0);
const sky = fs.readFileSync(path.join(root, 'GmProject/scripts/render_world_sky/render_world_sky.gml'), 'utf8');
assert.ok(sky.includes('var sunheight = env_sun_direction[Z]') && sky.includes('degtorad(42 - band * 2 / 7)'));
console.log('PASS: daylight, post-rain, frozen moisture, storm and high-sun rainbow gates');
