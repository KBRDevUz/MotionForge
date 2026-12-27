// Executes production loading draw/state logic with drawing primitives recorded
// Verifies layout/progress contracts, not GPU rendering or native window appearance
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const root = path.resolve(__dirname, '../..');
const script = name => fs.readFileSync(path.join(root, 'GmProject/scripts', name, name + '.gml'), 'utf8');

function adapt(source) {
  // A single '=' is equality inside GML conditions, assignment elsewhere
  let result = '', previous = 0;
  const expressions = /\bif\s*\(/g;
  let match;
  while ((match = expressions.exec(source))) {
    const open = source.indexOf('(', match.index);
    let depth = 1, quote = '', end = open + 1;
    for (; end < source.length && depth; end++) {
      const char = source[end];
      if (quote) {
        if (char === '\\') end++;
        else if (char === quote) quote = '';
      } else if (char === '"' || char === "'") quote = char;
      else if (char === '(') depth++;
      else if (char === ')') depth--;
    }
    result += source.slice(previous, open + 1) + source.slice(open + 1, end - 1).replace(/(?<![=!<>])=(?!=)/g, '==') + ')';
    previous = end; expressions.lastIndex = end;
  }
  return (result + source.slice(previous)).replace('var hintwid = hinttext = ""', 'var hintwid = hinttext == ""');
}

function setup() {
  const calls = [];
  const c = {
    clamp: (value, lo, hi) => Math.max(lo, Math.min(hi, value)), min: Math.min, max: Math.max, floor: Math.floor,
    string: String, string_width: text => text.length * 7,
    c_level_bottom: 'bottom', c_level_middle: 'middle', c_level_top: 'panel', c_accent: 'accent', c_text_main: 'text',
    c_text_secondary: 'secondary', c_border: 'border', c_input_background: 'input', c_black: 'black',
    a_text_main: 0.9, a_text_secondary: 0.6, a_border: 0.15,
    font_value: 'value', font_label: 'label', font_heading: 'heading-small', font_heading_big: 'heading', font_digits: 'digits', font_caption: 'caption',
    fa_left: 0, fa_center: 1, fa_right: 2, fa_top: 0,
    window_width: 960, window_height: 540, load_assets_width: 560, load_assets_height: 200,
    load_assets_stage: 'textures', load_assets_progress: 0.4, current_step: 0,
    e_window_taskbar_state: {NORMAL: 1}, obj_deactivate: 1, setting_home_screen_fullscreen: false,
    setting_minecraft_assets_version: '1.21', loadOkay: true,
    text_get: (key, arg) => key + (arg === undefined ? '' : ':' + arg),
    minecraft_assets_load: () => c.loadOkay,
  };
  for (const name of ['draw_clear', 'draw_box', 'draw_control_surface', 'draw_button_surface', 'draw_label', 'draw_outline', 'draw_dropshadow',
    'draw_set_font', 'clip_begin', 'clip_end', 'window_taskbar_progress_state_set', 'window_taskbar_progress_value_set',
    'window_flash', 'log', 'app_startup_interface', 'window_set_min_height', 'instance_deactivate_object', 'error', 'game_end'])
    c[name] = (...args) => calls.push({name, args});
  c.app = c;
  const context = vm.createContext(c);
  for (const name of ['draw_loading_bar', 'window_draw_load_assets'])
    vm.runInContext(adapt(script(name)), context, {filename: name + '.gml'});
  return {c, calls};
}

let scenarios = 0;
for (const [progress, expected] of [[-0.5, 0], [0, 0], [0.333, 31.968], [1, 96], [4, 96]]) {
  const {c, calls} = setup(); c.draw_loading_bar(10, 20, 100, 8, progress, '');
  const fill = calls.filter(call => call.name === 'draw_button_surface').at(-1);
  assert.ok(Math.abs(fill.args[2] - expected) < 1e-8, 'progress remains within the track');
  assert.equal(fill.args[4], 'accent', 'uses the selected accent rather than a fixed color');
  scenarios++;
}
{
  const {c, calls} = setup();
  c.draw_loading_bar(10, 20, 320, 8, 0.5, 'A very long resource filename that exceeds the loading popup width', 'Processing textures');
  const clips = calls.filter(call => call.name === 'clip_begin');
  assert.equal(clips.length, 2); assert.equal(calls.filter(call => call.name === 'clip_end').length, 2);
  assert.ok(clips[0].args[0] + clips[0].args[2] <= clips[1].args[0] - 12, 'caption and stage have separate bounds');
  assert.ok(clips[1].args[0] + clips[1].args[2] <= 330, 'stage stays inside the bar');
  scenarios++;
}
for (const [width, height] of [[320, 180], [450, 260], [960, 540], [1280, 720], [2560, 1440]]) {
  const {c, calls} = setup(); c.window_width = width; c.window_height = height;
  c.window_draw_load_assets();
  const panel = calls.find(call => call.name === 'draw_control_surface' && call.args[4] === 'panel');
  assert.ok(panel.args[0] >= 0 && panel.args[1] >= 0);
  assert.ok(panel.args[0] + panel.args[2] <= width && panel.args[1] + panel.args[3] <= height);
  const phase = calls.find(call => call.name === 'draw_label' && call.args[0] === 'load_assets/textures');
  assert.ok(phase, 'the actual loader stage is displayed');
  const track = calls.filter(call => call.name === 'draw_control_surface').at(-1);
  assert.ok(track.args[0] >= panel.args[0] && track.args[1] >= panel.args[1]);
  assert.ok(track.args[0] + track.args[2] <= panel.args[0] + panel.args[2]);
  assert.ok(track.args[1] + track.args[3] <= panel.args[1] + panel.args[3]);
  const percent = calls.find(call => call.name === 'draw_label' && call.args[0].startsWith('loading/percent'));
  assert.ok(percent.args[1] <= panel.args[0] + panel.args[2]);
  assert.equal(c.load_assets_stage, 'textures'); assert.equal(c.current_step, 1);
  assert.equal(calls.filter(call => call.name === 'app_startup_interface').length, 0);
  scenarios++;
}
for (const homeScreen of [false, true]) {
  const {c, calls} = setup(); c.load_assets_stage = 'done'; c.load_assets_progress = 0.9;
  c.setting_home_screen_fullscreen = homeScreen;
  c.window_draw_load_assets();
  assert.equal(c.load_assets_progress, 1); assert.equal(c.load_assets_stage, 'exit');
  const fill = calls.filter(call => call.name === 'draw_button_surface').at(-1);
  assert.equal(fill.args[2], 508, '100% is drawn before the loader closes');
  assert.equal(calls.filter(call => call.name === 'app_startup_interface').length, 0);
  c.window_draw_load_assets();
  assert.equal(calls.filter(call => call.name === 'app_startup_interface').length, 1);
  assert.equal(c.window_state, homeScreen ? 'startup' : '');
  scenarios++;
}
{
  const {c, calls} = setup(); c.loadOkay = false; c.window_draw_load_assets();
  assert.equal(calls.filter(call => call.name === 'game_end').length, 1);
  assert.equal(calls.filter(call => call.name === 'app_startup_interface').length, 0);
  scenarios++;
}
{
  const requests = [];
  const c = vm.createContext({window_fullscreen_set: enabled => requests.push(enabled)});
  vm.runInContext(script('action_setting_fullscreen'), c);
  c.action_setting_fullscreen(true); c.action_setting_fullscreen(false);
  assert.deepEqual(requests, [true, false], 'Settings forwards fullscreen state to the native frame-boundary request');
  scenarios++;
}
console.log(`PASS: ${scenarios} production loading/state/fullscreen-action scenarios; native/GPU appearance is outside this harness`);


