// Execute the actual pure GML helpers with engine primitives supplied by this harness
// This verifies control/math contracts, not native renderer or GPU behavior
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const root = path.resolve(__dirname, '../..');
const script = name => fs.readFileSync(path.join(root, 'GmProject/scripts', name, name + '.gml'), 'utf8');
const near = (actual, expected, message) => assert.ok(Math.abs(actual - expected) < 1e-8, `${message}: ${actual} != ${expected}`);
const vectorNear = (actual, expected, message) => expected.forEach((n, i) => near(actual[i], n, `${message}[${i}]`));
const rad = value => value * Math.PI / 180;
const clamp = (value, lo, hi) => Math.min(hi, Math.max(lo, value));
const vec3 = (x, y = x, z = x) => [x, y, z];

// The pose adapter keeps Euler values explicit so aim tests isolate shortest-arc
// and coincident/vertical handling from the engine's matrix decomposition
function pose(position, rotation, scale = vec3(1)) {
  const yaw = rad(rotation[2]);
  const pitch = rad(rotation[0]);
  const right = [Math.cos(yaw), -Math.sin(yaw), 0];
  const forward = [Math.sin(yaw) * Math.cos(pitch), Math.cos(yaw) * Math.cos(pitch), -Math.sin(pitch)];
  const up = [Math.sin(yaw) * Math.sin(pitch), Math.cos(yaw) * Math.sin(pitch), Math.cos(pitch)];
  const matrix = [right[0] * scale[0], right[1] * scale[0], right[2] * scale[0], 0,
    forward[0] * scale[1], forward[1] * scale[1], forward[2] * scale[1], 0,
    up[0] * scale[2], up[1] * scale[2], up[2] * scale[2], 0,
    ...position, 1];
  matrix.rotation = [...rotation];
  matrix.scale = [...scale];
  return matrix;
}
const copyMatrix = matrix => {
  const result = [...matrix];
  result.rotation = [...(matrix.rotation || vec3(0))];
  result.scale = [...(matrix.scale || vec3(1))];
  return result;
};
const replaceMatrix = (target, source) => {
  source.forEach((n, i) => { target[i] = n; });
  target.rotation = [...source.rotation];
  target.scale = [...source.scale];
};

const channels = ['CAM_FX_SHAKE_SEED', 'CAM_FX_SHAKE_SPEED_X', 'CAM_FX_SHAKE_SPEED_Y', 'CAM_FX_SHAKE_SPEED_Z',
  'CAM_FX_SHAKE_STRENGTH_X', 'CAM_FX_SHAKE_STRENGTH_Y', 'CAM_FX_SHAKE_STRENGTH_Z',
  'LOOK_AT_TARGET', 'LOOK_AT_OFFSET_X', 'LOOK_AT_OFFSET_Y', 'LOOK_AT_OFFSET_Z', 'LOOK_AT_BLEND',
  'CAM_ROTATE', 'POS_TARGET', 'ROT_TARGET', 'PATH_OBJ'];
const values = Object.fromEntries(channels.map((name, index) => [name, index]));
const context = vm.createContext({
  X: 0, Y: 1, Z: 2, e_value: values, e_tl_type: { CAMERA: 1 },
  floor: Math.floor, max: Math.max, min: Math.min, sqr: n => n * n, clamp,
  dcos: n => Math.cos(rad(n)), dsin: n => Math.sin(rad(n)),
  vec3, vec3_add: (a, b) => a.map((n, i) => n + b[i]),
  vec3_sub: (a, b) => a.map((n, i) => n - b[i]),
  vec3_mul: (a, b) => a.map(n => n * b),
  vec3_dot: (a, b) => a.reduce((sum, n, i) => sum + n * b[i], 0),
  point3D_copy: p => [...p], matrix_copy: copyMatrix,
  matrix_position: matrix => matrix.slice(12, 15),
  matrix_create: pose,
  matrix_remove_scale: matrix => replaceMatrix(matrix, pose(matrix.slice(12, 15), matrix.rotation)),
  matrix_remove_rotation: matrix => replaceMatrix(matrix, pose(matrix.slice(12, 15), vec3(0), matrix.scale)),
  matrix_rotation_global: matrix => [...matrix.rotation],
  matrix_multiply: (a, b) => pose(b.slice(12, 15), a.rotation, b.scale),
  point3D_mul_matrix: (p, matrix) => [0, 1, 2].map(i => p[0] * matrix[i] + p[1] * matrix[4 + i] + p[2] * matrix[8 + i] + matrix[12 + i]),
  point_direction_3d: (from, to) => {
    const delta = to.map((n, i) => n - from[i]);
    return [-Math.asin(delta[2] / Math.hypot(...delta)) * 180 / Math.PI, 0, Math.atan2(delta[0], delta[1]) * 180 / Math.PI];
  },
  matrix_build_projection_perspective_fov: (fov, aspect, near, far) => {
    const vertical = 1 / Math.tan(rad(fov) / 2);
    return [vertical / aspect, 0, 0, 0, 0, vertical, 0, 0, 0, 0, far / (far - near), 1, 0, 0, -near * far / (far - near), 0];
  },
  simplex1d_lib: n => Math.sin(n * 0.371),
  simplex2d_lib: (x, y) => Math.sin(x * 0.371 + y * 0.173),
  instance_exists: object => object != null && object.alive !== false,
  ds_list_size: list => list.length,
});
vm.runInContext(script('camera_cinematic_math'), context, { filename: 'camera_cinematic_math.gml' });
const statusSource = script('camera_cinematic_preset').split('function camera_cinematic_snapshot')[0].replaceAll('[|', '[');
vm.runInContext(statusSource, context, { filename: 'camera_cinematic_preset_status.gml' });

// A spherical lens must preserve every projection coefficient; only horizontal
// coverage changes for squeezed capture, including safe handling of zero input
const normal = context.camera_cinematic_projection(45, 16 / 9, 1, 1000);
const wide = context.camera_cinematic_projection(45, 16 / 9, 1, 1000, 2);
near(wide[0], normal[0] / 2, '2x horizontal capture');
for (let i = 1; i < normal.length; i++) near(wide[i], normal[i], 'unchanged vertical/depth coefficient');
near(context.camera_cinematic_projection(45, 16 / 9, 1, 1000, 0)[0], normal[0] * 4, 'minimum squeeze');
near(context.camera_cinematic_projection(45, 16 / 9, 1, 1000, 99)[0], normal[0] / 4, 'maximum squeeze');

// Seed zero exactly preserves the old noise inputs; seeking backwards and
// changing output FPS do not advance or randomize the camera noise
const shakeValues = channels.map(() => 0);
for (const axis of ['X', 'Y', 'Z']) {
  shakeValues[values['CAM_FX_SHAKE_SPEED_' + axis]] = 1.7;
  shakeValues[values['CAM_FX_SHAKE_STRENGTH_' + axis]] = 0.8;
}
const original = [...shakeValues];
const legacy = [context.simplex1d_lib(0.5 * 1.7) * 0.8,
  context.simplex2d_lib(0.5 * 1.7, 1000) * 0.8,
  context.simplex2d_lib(0.5 * 1.7, 2000) * 0.8];
vectorNear(context.camera_cinematic_shake(shakeValues, 15, 30), legacy, 'legacy seed zero');
vectorNear(context.camera_cinematic_shake(shakeValues, 30, 60), legacy, 'same real time');
context.camera_cinematic_shake(shakeValues, 500, 30);
vectorNear(context.camera_cinematic_shake(shakeValues, 15, 30), legacy, 'reverse seek');
assert.deepEqual(shakeValues, original, 'sampling must not mutate effect channels');
shakeValues[values.CAM_FX_SHAKE_SEED] = 47;
assert.notDeepEqual([...context.camera_cinematic_shake(shakeValues, 15, 30)], legacy, 'seed changes shake');
assert.ok([...context.camera_cinematic_shake(shakeValues, 1, 0)].every(Number.isFinite), 'zero tempo stays finite');

near(context.camera_cinematic_angle(350, 10, 0.5), 360, 'crossing 360 on short arc');
near(context.camera_cinematic_angle(-170, 170, 0.5), -180, 'crossing negative wrap');
near(context.camera_cinematic_angle(720, 10, 0), 720, 'zero blend preserves turns');
near(context.camera_cinematic_angle(350, 10, 2), 370, 'blend is clamped');

const base = pose([7, 8, 9], [0, 0, 350], [2, 3, 4]);
const preserved = context.camera_cinematic_aim(base, [7, 8, 9], vec3(0), 1);
vectorNear(preserved, base, 'coincident target keeps pose');
const vertical = context.camera_cinematic_aim(base, [7, 8, 100], vec3(0), 1);
near(vertical.rotation[2], 350, 'vertical target keeps yaw');
vectorNear(vertical.slice(12, 15), [7, 8, 9], 'aim preserves translation');
vectorNear(vertical.scale, [2, 3, 4], 'aim preserves scale');
const target = { matrix: pose([7, 108, 9], vec3(0)) };
const cam = { matrix: base, cinematic_aim_base: copyMatrix(base), value: channels.map(() => 0) };
cam.value[values.LOOK_AT_TARGET] = target;
cam.value[values.LOOK_AT_BLEND] = 1;
near(context.camera_cinematic_matrix(cam).rotation[2], 360, 'final target position is used');
target.matrix = pose([107, 8, 9], vec3(0));
near(context.camera_cinematic_matrix(cam).rotation[2], 450, 'later target movement takes effect immediately');
target.alive = false;
vectorNear(context.camera_cinematic_matrix(cam), base, 'deleted target retains valid matrix');
vectorNear(base.slice(12, 15), [7, 8, 9], 'aim input is immutable');

// Endpoint and radius invariants, including random-access sampling
const origin = [0, 0, 0];
const orientation = [0, 0, 0];
const ends = [[0, 32, 0], [0, -32, 0], [-32, 0, 0], [32, 0, 0], [0, 0, 32], [-32, 32, 0], [32, 32, 0]];
for (let preset = 0; preset <= 6; preset++) {
  vectorNear(context.camera_cinematic_move(origin, orientation, preset, 32, 0)[0], origin, 'move starts at current position');
  vectorNear(context.camera_cinematic_move(origin, orientation, preset, 32, 1)[0], ends[preset], 'move endpoint');
  vectorNear(context.camera_cinematic_move(origin, orientation, preset, 32, -1)[0], origin, 'negative progress clamped');
  vectorNear(context.camera_cinematic_move(origin, orientation, preset, 32, 2)[0], ends[preset], 'excess progress clamped');
  const middle = context.camera_cinematic_move(origin, orientation, preset, 32, 0.5);
  context.camera_cinematic_move(origin, orientation, preset, 32, 1);
  vectorNear(context.camera_cinematic_move(origin, orientation, preset, 32, 0.5)[0], middle[0], 'random access is stable');
}
for (const preset of [5, 6]) for (let frame = 0; frame <= 90; frame++) {
  const sample = context.camera_cinematic_move(origin, orientation, preset, 32, frame / 90);
  near(Math.hypot(sample[0][0], sample[0][1] - 32, sample[0][2]), 32, 'orbit radius is constant');
}
vectorNear(context.camera_cinematic_move([10, 20, 30], [0, 0, 90], 0, 32, 1)[0], [42, 20, 30], 'dolly follows camera yaw');
assert.deepEqual(origin, [0, 0, 0], 'move sampling must not mutate source values');

// Presets never replace existing keyframes or silently override constraint rigs
const presetCamera = { type: 1, value: channels.map(() => null), keyframe_list: [] };
assert.equal(context.camera_cinematic_preset_status(presetCamera, 0, 0, 90), '');
presetCamera.keyframe_list = [{ position: 50 }];
assert.equal(context.camera_cinematic_preset_status(presetCamera, 0, 0, 90), 'camera/cinematic/occupied');
assert.equal(context.camera_cinematic_preset_status(presetCamera, 0, 51, 90), '');
assert.equal(context.camera_cinematic_preset_status(presetCamera, 0, 51, 3601), 'camera/cinematic/frame_limit');
assert.equal(context.camera_cinematic_preset_status(presetCamera, 7, 51, 90), 'camera/cinematic/path_missing');
presetCamera.value[values.PATH_OBJ] = {};
assert.equal(context.camera_cinematic_preset_status(presetCamera, 7, 51, 90), '');
assert.equal(context.camera_cinematic_preset_status(presetCamera, 0, 51, 90), 'camera/cinematic/has_path');
presetCamera.value[values.PATH_OBJ] = null;
presetCamera.value[values.CAM_ROTATE] = true;
assert.equal(context.camera_cinematic_preset_status(presetCamera, 0, 51, 90), 'camera/cinematic/constraints');

// These checks target integrations that otherwise produce mismatched frames,
// culled edge lights or stale cached sun shadows when squeeze changes
assert.match(script('render_update_camera'), /camera_cinematic_shake\(/);
assert.match(script('view_shape_camera_frustum'), /camera_cinematic_shake\(/);
assert.match(script('render_world_start'), /cam_far, cam_lens_squeeze\)/);
assert.match(script('render_high_shadows'), /camera_cinematic_projection\(cam_fov, render_ratio, cam_near, cam_far_prev, cam_lens_squeeze\)/);
assert.match(script('render_high_shadows_update_cascades'), /fitsettings = \[ cam_near, cam_fov, render_ratio, cam_lens_squeeze/);
assert.match(script('render_high_shadows_update_cascades'), /sqr\(render_ratio \* cam_lens_squeeze\)/);
assert.match(script('view_update_surface'), /view\.surface_cam_lens_squeeze = cam_lens_squeeze/);
assert.match(script('view_update_gizmos'), /cam_lens_squeeze = view\.surface_cam_lens_squeeze/);
assert.match(script('view_click'), /cam_lens_squeeze = view\.surface_cam_lens_squeeze/);
assert.match(script('tab_frame_editor_look_at'), /offsetactions\[axis_edit\]/);
assert.doesNotMatch(script('tab_frame_editor_look_at'), /action_tl_frame_copy_pos_[xyz]/);
assert.match(script('camera_cinematic_preset'), /keyframe_select_amount = 0/);
assert.match(script('camera_cinematic_preset'), /tl_keyframe_select\(keyframe\)/);
console.log('Cinematic camera math, deterministic sampling, preset guards and integration contracts passed');
