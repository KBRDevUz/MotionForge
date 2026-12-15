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
  is_real: value => typeof value === 'number', abs: Math.abs,
  clamp: (value, lo, hi) => Math.max(lo, Math.min(hi, value)),
  render_weather_enabled: true, render_background: true,
  app: {env_weather: 'storm', env_weather_intensity: 1},
});
for (const name of ['weather_number', 'weather_mode', 'weather_rain_mode', 'weather_cloud_amount', 'weather_cloud_scale'])
  vm.runInContext(extract(name), context, {filename: name + '.gml'});

const modes = ['clear', 'rain', 'snow', 'hail', 'storm', 'drizzle', 'downpour', 'blizzard', 'overcast'];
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
assert.equal(context.weather_cloud_amount('clear', 1), 0);
assert.ok(context.weather_cloud_amount('storm', 1) > context.weather_cloud_amount('rain', 1));
assert.ok(context.weather_cloud_amount('blizzard', 1) > context.weather_cloud_amount('snow', 1));
for (const mode of ['rain', 'storm', 'drizzle', 'downpour']) assert.equal(context.weather_rain_mode(mode), true);
for (const mode of ['snow', 'hail', 'blizzard', 'overcast', 'clear']) assert.equal(context.weather_rain_mode(mode), false);
assert.equal(context.weather_cloud_scale(), 2.5);
context.render_background = false;
assert.equal(context.weather_cloud_scale(), 1);
context.render_background = true;
context.render_weather_enabled = false;
assert.equal(context.weather_cloud_scale(), 1);

const enums = fs.readFileSync(path.join(root, 'GmProject/scripts/enums/enums.gml'), 'utf8');
assert.ok(enums.indexOf('ENV_WEATHER_SNOW_RATE,') > enums.indexOf('CAM_FX_SHAKE_SEED,'), 'new serialized channels must be appended');
const cloud = fs.readFileSync(path.join(root, 'GmProject/scripts/env_sky_update/env_sky_update.gml'), 'utf8');
assert.ok(cloud.includes('render_weather_enabled && render_background'), 'cloud appearance must follow render inclusion');
assert.ok(cloud.includes('cloudlayers = 1 + floor(cloudweather * 3)'), 'overcast geometry remains bounded to four layers');
for (const renderer of ['render_world_sky_clouds', 'render_world_sky_clouds_fast']) {
  const code = fs.readFileSync(path.join(root, 'GmProject/scripts', renderer, renderer + '.gml'), 'utf8');
  const draws = code.split('\n').filter(line => line.includes('vbuffer_render(env_sky_clouds_vbuffer,'));
  assert.ok(draws.length > 0 && draws.every(line => line.includes('weather_cloud_scale()')), 'color and depth cloud geometry must agree');
}
console.log('PASS: all nine production weather modes, bounded overcast appearance, thick cloud pass consistency and appended snow channels');
