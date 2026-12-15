// Execute the actual GML settings actions and persistence fragment with engine primitives
// This checks settings behavior, not native rendering or visual layout
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const root = path.resolve(__dirname, '../..');
const script = name => fs.readFileSync(path.join(root, 'GmProject/scripts', name, name + '.gml'), 'utf8');
const requests = [];
const context = vm.createContext({
  setting_interface_scale_auto: true,
  setting_interface_scale: 1,
  interface_scale_set: value => requests.push(value),
  clamp: (value, lo, hi) => Math.max(lo, Math.min(hi, value)),
  value_get_real: (value, fallback) => typeof value === 'number' || typeof value === 'boolean' ? Number(value) : fallback,
});
for (const name of ['action_setting_interface_scale', 'action_setting_interface_scale_auto'])
  vm.runInContext(script(name), context, {filename: name + '.gml'});

for (let scale = 0.75; scale <= 3; scale += 0.25) {
  context.action_setting_interface_scale(scale);
  assert.equal(context.setting_interface_scale_auto, false);
  assert.equal(context.setting_interface_scale, scale);
  assert.equal(requests.at(-1), scale);
}
context.action_setting_interface_scale(0);
assert.equal(context.setting_interface_scale_auto, true);
assert.equal(context.setting_interface_scale, 3, 'Auto retains the manual preference');
assert.equal(requests.at(-1), 0);
context.action_setting_interface_scale_auto(false);
assert.equal(requests.at(-1), 3, 'returning to manual restores the previous size');
context.action_setting_interface_scale(1);
assert.equal(context.setting_interface_scale_auto, false);
assert.equal(requests.at(-1), 1, 'reset selects the normal manual size');

const loadSource = script('settings_load');
const loadStart = loadSource.indexOf('setting_interface_scale_auto = value_get_real(');
const loadEnd = loadSource.indexOf('\n\t\t\tsetting_separate_tool_modes', loadStart);
assert.ok(loadStart >= 0 && loadEnd > loadStart);
const loadScale = loadSource.slice(loadStart, loadEnd).replaceAll('[?', '[');
function restore(preference) {
  context.interfacemap = JSON.parse(JSON.stringify(preference));
  vm.runInContext(loadScale, context, {filename: 'settings_load_scale.gml'});
}
restore({scale_auto: false, scale: 0.75});
assert.equal(requests.at(-1), 0.75, 'small size survives JSON round trip');
restore({scale_auto: true, scale: 1.75});
assert.equal(requests.at(-1), 0, 'Auto is restored as a dynamic request');
assert.equal(context.setting_interface_scale, 1.75);
restore({scale_auto: false, scale: 99});
assert.equal(requests.at(-1), 3, 'legacy out-of-range settings are bounded');
restore({scale_auto: false, scale: 'invalid'});
assert.equal(requests.at(-1), 3, 'invalid JSON type retains the last valid preference');

const saved = {};
context.json_save_var = (key, value) => saved[key] = value;
context.json_save_var_bool = (key, value) => saved[key] = Boolean(value);
const saveLines = script('settings_save').split('\n').filter(line => /json_save_var(?:_bool)?\("scale(?:_auto)?"/.test(line));
assert.equal(saveLines.length, 2, 'existing preference schema is retained');
vm.runInContext(saveLines.join('\n'), context, {filename: 'settings_save_scale.gml'});
assert.deepEqual(saved, {scale: 3, scale_auto: false});

const menuStart = script('list_init').indexOf('case "settings/interface_scale":');
const menu = script('list_init').slice(menuStart).split('break')[0];
const choices = [...menu.matchAll(/menu_add_item\((\d+(?:\.\d+)?),/g)].map(match => Number(match[1]));
assert.deepEqual(choices, [0, 0.75, 1, 1.25, 1.5, 1.75, 2, 2.25, 2.5, 2.75, 3]);
const tab = script('tab_settings_interface');
assert.ok(tab.indexOf('"settings/interface_scale_reset"') < tab.indexOf('// Color theme'), 'reset remains at top of Appearance');
assert.ok(!tab.includes('if (interface_scale_default_get() > 1)'), 'standard DPI displays also show scale controls');
console.log('PASS: actual GML manual/Auto/reset actions, saved settings round trip, menu range and control visibility');
