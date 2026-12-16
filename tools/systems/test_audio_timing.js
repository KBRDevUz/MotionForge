// Exercise the production audio time conversion with ordinary engine primitives.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const root = path.resolve(__dirname, '../..');
const read = name => fs.readFileSync(path.join(root, 'GmProject/scripts', name, name + '.gml'), 'utf8');
const source = read('tl_keyframe_length');
const fn = source.match(/function tl_audio_start_position\([^)]*\)\s*\{[^}]*\}/)[0].replace(/\bmod\b/g, '%');
const context = vm.createContext({max: Math.max});
vm.runInContext(fn, context);
const time = context.tl_audio_start_position;
assert.equal(time(0, 0, 1, 10), 0);
assert.equal(time(1, 2, 2, 10), 6);
assert.equal(time(5, 2, 2, 10), 4);
assert.equal(time(2, 4, 0.5, 10), 3);
assert.equal(time(-1, 0, 1, 10), 0);
assert.equal(time(1, 2, 0, 10), 0);
assert.equal(time(1, 2, 1, 0), 0);
for (const name of ['action_tl_play_start', 'tl_update_values'])
    assert.ok(read(name).includes('tl_audio_start_position('));
assert.ok(read('tl_update_values').includes('app.window_state != "export_movie"'));
console.log('PASS: native audio seek, pitch, loop offset, zero-length guard and playback wiring');
