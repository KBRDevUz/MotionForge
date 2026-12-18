// Execute production GML control flow with engine, UI and native filesystem boundaries stubbed
// Native snapshot verification/atomic file writes have their own C++ tests
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const root = path.resolve(__dirname, '../..');
const scripts = [
  'asset_prepare_import', 'asset_load', 'project_load_start', 'project_load',
  'action_toolbar_open', 'action_toolbar_save', 'action_toolbar_save_as',
  'json_save_start', 'project_save_start', 'project_save_done', 'project_save', 'project_save_as',
  'project_recovery_snapshot', 'project_recovery_checkpoint', 'project_recovery_open',
  'project_ensure_workspace', 'app_event_game_end', 'app_startup', 'app_event_step',
];

// Only syntax differences are adapted: GML equality, map/list access, and with(instance)
// All application branches, assignments and calls below come from the checked-out files
function toJavaScript(source) {
  const tokens = source.match(/\/\/[^\n]*|#[^\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\s+|[A-Za-z_$][\w$]*|\d+(?:\.\d+)?|\[\?|\[\||==|!=|<=|>=|\+=|-=|\+\+|--|&&|\|\||[^\s]/g) || [];
  const meaningful = tokens.map((text, index) => ({text, index})).filter(token => !/^\s|^\/\/|^#/.test(token.text));
  const parentheses = [];
  for (let i = 0; i < meaningful.length; i++) {
    const token = meaningful[i];
    if (token.text === '(') {
      const previous = meaningful[i - 1]?.text;
      const beforePrevious = meaningful[i - 2]?.text;
      const parameters = beforePrevious === 'function';
      parentheses.push(parameters || parentheses.at(-1) === 'parameters' ? 'parameters' : previous === 'for' ? 'for-init' : 'expression');
    } else if (token.text === ')') {
      parentheses.pop();
    } else if (token.text === ';' && parentheses.at(-1) === 'for-init') {
      parentheses[parentheses.length-1]='for-condition';
    } else if (token.text === ';' && parentheses.at(-1) === 'for-condition') {
      parentheses[parentheses.length-1]='for-update';
    } else if (token.text === '=' && ['expression','for-condition'].includes(parentheses.at(-1))) {
      tokens[token.index] = '==';
    } else if (token.text === '[?' || token.text === '[|') {
      tokens[token.index] = '[';
    }
  }
  let adapted = tokens.map(token => /^\/\/|^#/.test(token) ? '' : token).join('');
  let serial = 0;
  // Nested expressions are handled while preserving quoted strings
  adapted = adapted.replace(/\bwith\s*\(/g, () => '__gml_with__(');
  for (;;) {
    const start = adapted.indexOf('__gml_with__(');
    if (start < 0) break;
    const open = start + '__gml_with__'.length;
    let depth = 1, quote = '', end = open + 1;
    for (; end < adapted.length && depth; end++) {
      const char = adapted[end];
      if (quote) {
        if (char === '\\') end++;
        else if (char === quote) quote = '';
      } else if (char === '"' || char === "'") quote = char;
      else if (char === '(') depth++;
      else if (char === ')') depth--;
    }
    assert.equal(depth, 0, 'balanced GML with statement');
    const expression = adapted.slice(open + 1, end - 1);
    const name = '__gml_scope_' + serial++;
    adapted = adapted.slice(0, start) + `for (const ${name} of gml_instances(${expression})) with (${name})` + adapted.slice(end);
  }
  return adapted;
}

const sources = Object.fromEntries(scripts.map(name => [name,
  toJavaScript(fs.readFileSync(path.join(root, 'GmProject/scripts', name, name + '.gml'), 'utf8'))]));

function scenario(options = {}) {
  const events = [], writes = [], snapshots = [], buffers = new Set([41]);
  const files = new Set(['/input/scene.prisma', '/input/model.bbmodel', '/input/scene.proj',
    '/input/native.miproject', '/input/legacy.mproj', '/input/bad.miproject',
    '/converted/scene.miobject', '/recovery/session/snapshot.miproject',
    '/runtime/legacy', '/runtime/language']);
  const directories = new Set(['/old/', '/draft/', '/projects/', '/projects/NewScene']);
  const answers = [...(options.answers || [])];
  const confirmations = [...(options.confirmations || [])];
  const record = (type, ...args) => events.push({type, args});
  let nextBuffer = 100;
  const c = {
    project_file: options.draft ? '' : '/old/OldScene.miproject',
    project_folder: options.emptyFolder ? '' : options.draft ? '/draft/' : '/old/',
    project_name: 'OldScene', project_author: 'OldAuthor', project_description: 'OldDescription',
    project_changed: options.dirty ?? true, recent_add_wait: false, project_tempo: 30,
    project_timeline_list: options.emptyScene ? [] : ['old-timeline'], scene: ['old-scene'],
    history_undo: false, history_redo: false, history_data: {filename: ''}, history_count: 4,
    benchmark_mode: options.benchmark || false, startup_error: false,
    window_state: '', window_busy: '', recovery_startup_pending: false, startup_open_pending: '',
    popup_current: null, prisma_asset_sessions: [], view_main: {camera: 'work', effects: false}, view_camera_work: 'work',
    array_length: a => a.length, array_add: (a,b) => a.push(b),
    load_folder: '/previous-load/', save_folder: '/previous-save/',
    json_filename: '/prior.json', json_indent: 3, json_empty: false, json_add_comma: true,
    buffer_current: 41, buffer_grow: 1, setting_backup_amount: 5,
    setting_project_folder: '/projects/', popup_save_as: {folder: 'NewScene',
      tbx_name: {text: 'NewScene'}, tbx_author: {text: 'NewAuthor'}, tbx_description: {text: 'NewDescription'}},
    project_format: 36, load_format: 36,
    e_project: {FORMAT_110_PRE_1: 24, FORMAT_100_DEMO_2: 6}, e_toast: {POSITIVE: 1},
    e_window: {MAIN: 0}, e_temp_type: {PARTICLE_SPAWNER: 1},
    mc_res: -1, obj_template: [], obj_timeline: [], obj_resource: [],
    lib_preview: {update: false}, res_preview: {update: false},
    popup_import_image: {filenames: []}, unzip_directory: '/unzipped/',
    debug_mode: false, keyboard_string: '', textbox_input: '', current_step: 0,
    gamespeed_fps: 0, window_list: [], legacy_file: '/runtime/legacy', language_file: '/runtime/language',
    gml_instances: value => value == null ? [] : Array.isArray(value) ? value : [value],
    is_cpp: () => options.cpp !== false,
    motionforge_startup_file: () => options.startupFile || '',
    motionforge_forwarded_file: () => '',
    file_exists_lib: file => files.has(file), directory_exists_lib: folder => directories.has(folder),
    directory_create_lib: folder => { record('mkdir', folder); if (!options.mkdirFail) directories.add(folder); },
    filename_ext: file => path.posix.extname(file), filename_name: file => path.posix.basename(file),
    filename_dir: file => path.posix.dirname(file) + '/',
    filename_new_ext: (file, ext) => file.slice(0, file.length - path.posix.extname(file).length) + ext,
    filename_get_valid: value => value,
    string_lower: value => value.toLowerCase(), string_contains: (text, value) => text.includes(value),
    string_pos: (needle, haystack) => haystack.indexOf(needle) + 1,
    is_real: value => typeof value === 'number' && Number.isFinite(value),
    is_string: value => typeof value === 'string',
    ds_map_valid: value => value != null && typeof value === 'object' && !Array.isArray(value),
    ds_map_destroy: map => record('map-destroy', map), ds_list_size: list => list.length,
    ds_list_add: (list, value) => list.push(value),
    text_get: key => key, message_set_caption: caption => record('caption', caption),
    show_message: message => record('message', message), error: message => record('error', message),
    log: () => {}, debug_timer_start: () => {}, debug_timer_stop: () => {},
    show_message_ext: () => { record('confirm'); return answers.length ? answers.shift() : 1; },
    motionforge_confirm_changes: () => { record('confirm'); return answers.length ? answers.shift() : 1; },
    plugin_sdk_sync_ui: () => record('plugin-sdk-sync'),
    motionforge_ai_panel_active: () => false,
    motionforge_forwarded_file: () => '',
    question: message => { record('question', message); return confirmations.length ? confirmations.shift() : true; },
    file_dialog_open_project: () => { record('project-browser'); return options.browserFile || ''; },
    file_dialog_open_asset: () => { record('asset-browser'); return options.browserFile || ''; },
    motionforge_prisma_inspect: file => { record('inspect', file); return options.inspection ?? 'Prisma3D native format analysis\nOK'; },
    motionforge_prisma_workspace_root: () => '/projects/prism/',
    motionforge_prisma_is_workspace: folder => Boolean(options.prismaWorkspace && (folder === '/converted/' || folder === '/draft/')),
    motionforge_prisma_copy_workspace: (source, destination) => {record('prisma-copy', source, destination);return !options.copyFail;},
    motionforge_prisma_discard_workspace: folder => {record('prisma-discard',folder);return true;},
    motionforge_prisma_convert: (file, tempo) => { record('convert', file, tempo); return options.converted ?? '/converted/scene.miobject'; },
    motionforge_blockbench_convert: (file, tempo) => { record('blockbench-convert', file, tempo); return options.converted ?? '/converted/scene.miobject'; },
    motionforge_prisma_extract: file => { record('extract', file); return 'extracted'; },
    motionforge_recovery_last_error: () => 'controlled failure',
    motionforge_recovery_workspace: () => {
      record('workspace'); const result = options.workspace ?? '/recovery/workspace/';
      if (result) directories.add(result); return result;
    },
    motionforge_recovery_is_snapshot: file => file.startsWith('/recovery/session/'),
    motionforge_recovery_prepare_restore: file => {
      record('restore-copy', file); const result = options.restore ?? '/recovery/restored/';
      if (result) directories.add(result); return result;
    },
    motionforge_recovery_choose: startup => { record('choose-recovery', startup); return options.recoveryChoice || ''; },
    motionforge_recovery_clean_exit: () => record('clean-exit'),
    motionforge_recovery_write: (buffer, length, file, folder, reason, count) => {
      record('checkpoint', reason); snapshots.push({buffer, length, file, folder, reason, count, scene: [...c.scene]});
      return options.checkpointFail ? '' : '/recovery/session/snapshot.miproject';
    },
    motionforge_project_write: (buffer, length, file) => {
      record('write', file); writes.push({buffer, length, file, name: c.project_name, folder: c.project_folder});
      if (options.saveFail) return false; files.add(file); return true;
    },
    file_rename_lib: (from, to) => { record('rename', from, to); if (!files.has(from)) return false; files.delete(from); files.add(to); return true; },
    buffer_create: () => { buffers.add(nextBuffer); return nextBuffer++; },
    buffer_tell: () => 100, buffer_delete: buffer => { record('buffer-delete', buffer); buffers.delete(buffer); },
    json_save_object_start: () => { c.json_indent++; c.json_empty = true; },
    json_save_object_done: () => { c.json_indent--; }, json_save_var: () => {},
    json_save_done: () => { record('fallback-write'); buffers.delete(c.buffer_current); },
    version_get: () => 'test',
    json_load: file => {
      record('parse', file);
      return options.invalidProject ? null : options.projectData ?? {format: 36, project: {name: 'LoadedScene', tempo: 12}, render: {}, environment: {}, markers: []};
    },
    project_load_legacy_start: file => { record('parse-legacy', file); c.load_format = 11; c.buffer_current = 77; return !options.invalidProject; },
    project_reset: () => {
      record('reset'); c.project_file = ''; c.project_folder = ''; c.project_name = '';
      c.project_changed = false; c.project_tempo = 24; c.scene = []; c.project_timeline_list = [];
    },
    project_reset_loaded: () => record('reset-loaded'),
    project_load_project: project => { if (project) { c.project_name = project.name ?? ''; c.project_tempo = project.tempo; } },
    project_load_objects: () => { record('load-objects'); c.scene.push('new-scene'); c.project_timeline_list.push('new-timeline'); },
    project_load_legacy_project: () => { c.project_name = 'LegacyScene'; },
    project_load_legacy_objects: () => { record('load-objects'); c.scene.push('legacy-scene'); },
    project_load_legacy_beta: () => { record('load-objects'); c.scene.push('legacy-scene'); },
    history_set: () => { record('history-set'); c.history_count++; c.project_changed = true; return {filename: ''}; },
    history_save_loaded: () => record('history-loaded'), history_destroy_loaded: () => record('history-undo'),
    popup_save_as_clear: () => record('save-as-clear'), popup_show: () => record('popup-show'),
    popup_close: () => record('popup-close'), toast_new: () => record('toast'), toast_add_action: () => {},
    open_url: () => {}, settings_save: () => record('settings-save'), audio_stop_all: () => record('audio-stop'),
    zip_is_resource_pack: () => false, unzip_asset: () => '', unzip: () => {}, file_find_single: () => '',
    window_get_current: () => options.window ?? 0, window_mouse_is_active: () => false,
    game_get_speed: () => 60, keyboard_check_pressed: () => false,
  };
  for (const name of ['project_save_project', 'project_save_render', 'project_save_environment', 'project_save_objects',
    'project_save_markers', 'project_load_render', 'project_load_environment', 'project_load_markers',
    'project_load_find_save_ids', 'project_load_update', 'project_update_counts', 'view_changed',
    'project_load_legacy_environment', 'project_load_legacy_work_camera', 'tl_update_length', 'tl_update_list',
    'app_update_window', 'app_update_mouse', 'app_update_micro_animations', 'load_update', 'app_place_update',
    'app_update_keybinds', 'app_update_keyboard', 'app_update_play', 'app_update_animate', 'app_update_previews',
    'app_update_backup', 'app_update_recent', 'app_update_work_camera', 'app_update_caption', 'app_update_toasts',
    'app_update_interface', 'app_update_audio_scrub', 'app_update_lists', 'app_update_minecraft_resources',
    'texture_startup', 'vertex_format_startup', 'app_startup_lists', 'app_startup_collapse',
    'app_startup_micro_animations', 'app_startup_window', 'app_startup_themes', 'app_startup_fonts',
    'app_startup_interface_lists', 'app_startup_keybinds', 'app_startup_recent', 'toasts_startup',
    'json_startup', 'settings_startup', 'project_startup', 'camera_startup', 'render_startup',
    'minecraft_game_startup', 'motionforge_updates_startup']) c[name] = () => record(name);
  for (const name of ['lib_startup', 'file_lib_startup', 'shader_startup', 'legacy_startup', 'minecraft_assets_startup'])
    c[name] = () => { record(name); return options.startupFail !== name; };
  c.missing_file = () => false;
  c.app = c;
  c.obj_resource = [{id: 1, save: false, filename: 'texture.png', res_save() {
    record('resource-copy', c.load_folder, c.save_folder, this.filename);
  }}];
  const context = vm.createContext(c);
  for (const [name, source] of Object.entries(sources)) vm.runInContext(source, context, {filename: name + '.gml'});
  return {c, events, writes, snapshots, files, directories, buffers,
    count: type => events.filter(event => event.type === type).length,
    index: type => events.findIndex(event => event.type === type)};
}

function identity(c) {
  return Object.fromEntries(['project_file', 'project_folder', 'project_name', 'project_author',
    'project_description', 'project_changed', 'recent_add_wait', 'project_tempo', 'history_count']
    .map(key => [key, c[key]]));
}
function preserved(s, before) {
  assert.deepEqual(identity(s.c), before);
  assert.deepEqual(s.c.scene, ['old-scene']);
  assert.equal(s.count('reset'), 0);
}
const cases = [];
const test = (name, run) => cases.push({name, run});

test('cancelled Open browser does not save, checkpoint or reset', () => {
  const s = scenario(); const before = identity(s.c);
  assert.equal(s.c.action_toolbar_open(), false); preserved(s, before);
  assert.equal(s.count('confirm'), 0); assert.equal(s.count('checkpoint'), 0); assert.equal(s.writes.length, 0);
});
test('cancelled asset browser does not checkpoint or allocate storage', () => {
  const s = scenario({draft: true, emptyFolder: true}); const before = identity(s.c);
  assert.equal(s.c.asset_load(), false); preserved(s, before);
  assert.equal(s.count('checkpoint'), 0); assert.equal(s.count('workspace'), 0);
});
for (const entry of ['project_load', 'asset_load']) {
  test(entry + ': Prisma import converts automatically without extra dialogs', () => {
    const s = scenario();
    assert.equal(s.c[entry]('/input/scene.prisma'), true);
    assert.equal(s.count('checkpoint'), 1);
    assert.equal(s.count('convert'), 1);
    assert.equal(s.count('question'), 0);
    assert.equal(s.count('asset-browser'), 0);
  });
  test(entry + ': checkpoint failure blocks conversion before scene mutation', () => {
    const s = scenario({checkpointFail: true}); const before = identity(s.c);
    assert.equal(s.c[entry]('/input/scene.prisma'), false); preserved(s, before);
    assert.equal(s.count('inspect'), 0); assert.equal(s.count('convert'), 0);
  });
  for (const converted of ['', 'conversion error: unsupported geometry']) {
    test(entry + ': failed converter result ' + JSON.stringify(converted) + ' preserves current scene', () => {
      const s = scenario({converted}); const before = identity(s.c);
      assert.equal(s.c[entry]('/input/scene.prisma'), false); preserved(s, before);
      assert.equal(s.count('history-set'), 0); assert.equal(s.count('workspace'), 0);
    });
  }
  test(entry + ': Blockbench converter failure preserves current scene', () => {
    const s = scenario({converted: ''}); const before = identity(s.c);
    assert.equal(s.c[entry]('/input/model.bbmodel'), false); preserved(s, before);
    assert.equal(s.count('blockbench-convert'), 1); assert.equal(s.count('workspace'), 0);
  });
  test(entry + ': malformed native JSON preserves current scene and history', () => {
    const s = scenario({invalidProject: true}); const before = identity(s.c);
    assert.equal(s.c[entry]('/input/bad.miproject'), false); preserved(s, before);
    assert.equal(s.count('history-set'), 0);
  });
}
test('snapshot preserves dirty identity, serialization state and working folders', () => {
  const s = scenario({draft: true}); const before = identity(s.c);
  const keys = ['buffer_current', 'json_filename', 'json_indent', 'json_empty', 'json_add_comma', 'load_folder', 'save_folder'];
  const serializer = Object.fromEntries(keys.map(key => [key, s.c[key]]));
  assert.equal(s.c.project_recovery_checkpoint('before-open'), true); preserved(s, before);
  assert.deepEqual(Object.fromEntries(keys.map(key => [key, s.c[key]])), serializer);
  assert.deepEqual(s.snapshots[0].scene, ['old-scene']); assert.deepEqual([...s.buffers], [41]);
});
test('failed snapshot also restores serialization state and working folders', () => {
  const s = scenario({checkpointFail: true}); const before = identity(s.c);
  assert.equal(s.c.project_recovery_checkpoint('before-import'), false); preserved(s, before);
  assert.equal(s.c.buffer_current, 41); assert.equal(s.c.json_filename, '/prior.json');
  assert.equal(s.c.load_folder, '/previous-load/'); assert.equal(s.c.save_folder, '/previous-save/');
  assert.deepEqual([...s.buffers], [41]);
});
test('empty clean scene and benchmark skip recovery writes', () => {
  for (const options of [{dirty: false, emptyScene: true}, {dirty: false, emptyScene: false}, {benchmark: true}]) {
    const s = scenario(options);
    assert.equal(s.c.project_recovery_checkpoint('before-open'), true); assert.equal(s.snapshots.length, 0);
  }
});
test('successful foreign Open checkpoints old scene before reset and remains a draft', () => {
  const s = scenario(); assert.equal(s.c.project_load('/input/scene.prisma'), true);
  assert.ok(s.index('checkpoint') < s.index('convert'));
  assert.ok(s.index('convert') < s.index('reset')); assert.ok(s.index('workspace') < s.index('reset'));
  assert.equal(s.c.project_file, ''); assert.equal(s.c.project_folder, '/recovery/workspace/');
  assert.equal(s.c.project_changed, true); assert.equal(s.c.recent_add_wait, false); assert.equal(s.c.project_tempo, 30);
  assert.deepEqual(s.snapshots[0].scene, ['old-scene']); assert.deepEqual(s.c.scene, ['new-scene']);
});
test('foreign Open workspace failure happens before reset', () => {
  const s = scenario({workspace: ''}); const before = identity(s.c);
  assert.equal(s.c.project_load('/input/scene.prisma'), false); preserved(s, before);
});
test('accepted asset import allocates draft workspace only after conversion', () => {
  const s = scenario({draft: true, emptyFolder: true});
  assert.equal(s.c.asset_load('/input/scene.prisma'), true);
  assert.ok(s.index('convert') < s.index('workspace')); assert.ok(s.index('parse') < s.index('history-set'));
  assert.equal(s.c.project_file, ''); assert.equal(s.c.project_folder, '/recovery/workspace/');
  assert.equal(s.count('reset'), 0); assert.deepEqual(s.c.scene, ['old-scene', 'new-scene']);
});
test('malformed native asset does not allocate storage for an empty-folder draft', () => {
  const s = scenario({draft: true, emptyFolder: true, invalidProject: true}); const before = identity(s.c);
  assert.equal(s.c.asset_load('/input/bad.miproject'), false); preserved(s, before);
  assert.equal(s.count('workspace'), 0); assert.equal(s.count('history-set'), 0);
});
test('asset workspace failure preserves scene and history after successful parsing', () => {
  const s = scenario({draft: true, emptyFolder: true, workspace: ''}); const before = identity(s.c);
  assert.equal(s.c.asset_load('/input/native.miproject'), false); preserved(s, before);
  assert.ok(s.index('parse') < s.index('workspace')); assert.equal(s.count('history-set'), 0);
});
test('unknown asset extension is rejected before workspace allocation or undo mutation', () => {
  const s = scenario({draft: true, emptyFolder: true}); const before = identity(s.c);
  s.files.add('/input/unsupported.xyz');
  assert.equal(s.c.asset_load('/input/unsupported.xyz'), false); preserved(s, before);
  assert.equal(s.count('workspace'), 0); assert.equal(s.count('history-set'), 0);
});
test('restore creates a checked workspace before reset and remains an unsaved copy', () => {
  const s = scenario({recoveryChoice: '/recovery/session/snapshot.miproject'});
  assert.equal(s.c.project_recovery_open(), true);
  assert.ok(s.index('checkpoint') < s.index('restore-copy')); assert.ok(s.index('restore-copy') < s.index('reset'));
  assert.equal(s.c.project_file, ''); assert.equal(s.c.project_folder, '/recovery/restored/');
  assert.equal(s.c.load_folder, '/recovery/restored/'); assert.equal(s.c.project_changed, true); assert.equal(s.c.recent_add_wait, false);
});
test('failed restore copy preserves the current project', () => {
  const s = scenario({restore: '', recoveryChoice: '/recovery/session/snapshot.miproject'}); const before = identity(s.c);
  assert.equal(s.c.project_recovery_open(), false); preserved(s, before);
});
test('draft Save opens Save As without writing or manufacturing a saved identity', () => {
  const s = scenario({draft: true}); const before = identity(s.c);
  assert.equal(s.c.action_toolbar_save(), false); preserved(s, before);
  assert.equal(s.count('popup-show'), 1); assert.equal(s.writes.length, 0);
});
test('failed Save retains dirty state and suppresses success toast', () => {
  const s = scenario({saveFail: true}); const before = identity(s.c);
  assert.equal(s.c.action_toolbar_save(), false); preserved(s, before);
  assert.equal(s.writes.length, 1); assert.equal(s.count('toast'), 0);
});
test('failed Save during Open prevents checkpoint, reset and replacement', () => {
  const s = scenario({saveFail: true, answers: [0]}); const before = identity(s.c);
  assert.equal(s.c.action_toolbar_open('/input/native.miproject'), false); preserved(s, before);
  assert.equal(s.count('checkpoint'), 0); assert.equal(s.count('parse'), 0);
});
test('failed Save during Close prevents clean exit and retains dirty scene', () => {
  const s = scenario({saveFail: true, answers: [0]}); const before = identity(s.c);
  assert.equal(s.c.app_event_game_end(), false); preserved(s, before);
  assert.equal(s.count('clean-exit'), 0); assert.equal(s.count('settings-save'), 0); assert.equal(s.count('audio-stop'), 0);
});
for (const operation of ['open', 'close']) {
  test('draft ' + operation + ' with Save selected opens Save As and suspends destructive operation', () => {
    const s = scenario({draft: true, answers: [0]}); const before = identity(s.c);
    const result = operation === 'open' ? s.c.action_toolbar_open('/input/native.miproject') : s.c.app_event_game_end();
    assert.equal(result, false); preserved(s, before); assert.equal(s.count('popup-show'), 1);
    assert.equal(s.count('clean-exit'), 0); assert.equal(s.writes.length, 0);
  });
  test('Cancel in ' + operation + ' confirmation preserves current scene', () => {
    const s = scenario({answers: [2]}); const before = identity(s.c);
    const result = operation === 'open' ? s.c.action_toolbar_open('/input/native.miproject') : s.c.app_event_game_end();
    assert.equal(result, false); preserved(s, before); assert.equal(s.count('clean-exit'), 0); assert.equal(s.writes.length, 0);
  });
}
for (const draft of [true, false]) {
  test((draft ? 'draft' : 'saved project') + ' Save As failure restores prior identity and keeps dialog open', () => {
    const s = scenario({draft, saveFail: true}); const before = identity(s.c);
    assert.equal(s.c.project_save_as(), false); preserved(s, before);
    assert.equal(s.c.load_folder, '/previous-load/'); assert.equal(s.c.save_folder, '/previous-save/');
    assert.equal(s.count('popup-close'), 0); assert.equal(s.count('toast'), 0);
  });
}
test('Save As success commits identity after writing and closes the dialog', () => {
  const s = scenario({draft: true}); assert.equal(s.c.project_save_as(), true);
  assert.equal(s.c.project_file, '/projects/NewScene/NewScene.miproject'); assert.equal(s.c.project_name, 'NewScene');
  assert.equal(s.c.project_changed, false); assert.equal(s.c.recent_add_wait, true);
  assert.ok(s.index('resource-copy') < s.index('write')); assert.ok(s.index('write') < s.index('popup-close'));
  assert.deepEqual(s.events.find(event => event.type === 'resource-copy').args.slice(0, 2), ['/draft/', '/projects/NewScene']);
});
test('failed Save As of a clean saved project restores its original clean state', () => {
  const s = scenario({dirty: false, saveFail: true}); const before = identity(s.c);
  assert.equal(s.c.project_save_as(), false); preserved(s, before);
  assert.equal(s.count('popup-close'), 0);
});
test('Save As destination directory failure preserves identity before copying resources', () => {
  const s = scenario({draft: true, mkdirFail: true}); const before = identity(s.c);
  s.directories.delete('/projects/NewScene');
  assert.equal(Boolean(s.c.project_save_as()), false); preserved(s, before);
  assert.equal(s.count('resource-copy'), 0); assert.equal(s.writes.length, 0); assert.equal(s.count('popup-close'), 0);
});
test('legacy conversion write failure retains original file and a dirty loaded scene', () => {
  const s = scenario({saveFail: true}); assert.equal(s.c.project_load('/input/legacy.mproj'), true);
  assert.deepEqual(s.c.scene, ['legacy-scene']); assert.equal(s.c.project_changed, true); assert.equal(s.c.recent_add_wait, false);
  assert.equal(s.count('rename'), 0); assert.ok(s.files.has('/input/legacy.mproj'));
});
test('legacy conversion renames source only after successful native save', () => {
  const s = scenario(); assert.equal(s.c.project_load('/input/legacy.mproj'), true);
  assert.ok(s.index('write') >= 0 && s.index('write') < s.index('rename'));
  assert.equal(s.c.project_changed, false); assert.ok(s.files.has('/input/legacy.mproj.old'));
});
test('startup does not offer recovery before successful initialization', () => {
  const s = scenario({startupFail: 'minecraft_assets_startup'});
  assert.equal(s.c.app_startup(), false); assert.equal(s.c.recovery_startup_pending, false);
  assert.equal(s.count('choose-recovery'), 0); assert.equal(s.c.startup_error, true);
});
test('recovery chooser waits for ready main window and is offered once', () => {
  const s = scenario(); assert.equal(s.c.app_startup(), true); assert.equal(s.c.recovery_startup_pending, true);
  for (const state of ['load_assets', 'new_assets', 'export_movie', 'export_image']) {
    s.c.window_state = state; s.c.app_event_step(); assert.equal(s.count('choose-recovery'), 0);
  }
  s.c.window_state = ''; s.c.window_busy = 'import'; s.c.app_event_step(); assert.equal(s.count('choose-recovery'), 0);
  s.c.window_busy = ''; s.c.app_event_step(); assert.equal(s.count('choose-recovery'), 1);
  assert.equal(s.c.recovery_startup_pending, false); s.c.app_event_step(); assert.equal(s.count('choose-recovery'), 1);
});
test('secondary windows do not consume the startup recovery offer', () => {
  const s = scenario({window: 1}); s.c.recovery_startup_pending = true; s.c.app_event_step();
  assert.equal(s.count('choose-recovery'), 0); assert.equal(s.c.recovery_startup_pending, true);
});

test('explicit shell project opens once after resources are ready, without a recovery prompt', () => {
  const s = scenario({startupFile: '/input/native.miproject', dirty: false});
  assert.equal(s.c.app_startup(), true);
  assert.equal(s.c.recovery_startup_pending, false);
  s.c.window_state = 'load_assets'; s.c.app_event_step(); assert.equal(s.count('reset'), 0);
  s.c.window_state = 'startup'; s.c.app_event_step();
  assert.equal(s.c.startup_open_pending, ''); assert.equal(s.c.window_state, '');
  assert.equal(s.count('reset'), 1); assert.equal(s.count('choose-recovery'), 0);
  s.c.app_event_step(); assert.equal(s.count('reset'), 1);
});
test('shell asset route preserves the current scene and remains unsaved', () => {
  const s = scenario({startupFile: '/input/native.miobject', draft: true, dirty: false});
  s.files.add('/input/native.miobject');
  let routed = '';
  s.c.asset_load = filename => { routed = filename; return true; };
  s.c.app_startup(); s.c.window_state = 'startup'; s.c.app_event_step();
  assert.equal(routed, '/input/native.miobject'); assert.equal(s.count('reset'), 0);
  assert.equal(s.c.project_file, ''); assert.equal(s.c.window_state, '');
});
test('failed shell open is consumed without repeatedly interrupting the user', () => {
  const s = scenario({startupFile: '/missing/project.miproject', dirty: false});
  s.c.app_startup(); s.c.window_state = 'startup'; s.c.app_event_step();
  assert.equal(s.c.startup_open_pending, ''); assert.equal(s.c.window_state, 'startup');
  assert.equal(s.count('reset'), 0); s.c.app_event_step(); assert.equal(s.count('choose-recovery'), 0);
});

test('Prisma display name survives opaque converter path and native save/reopen', () => {
  const meta = {format: 36, project: {name: 'opaque', tempo: 30}, prisma_import: {sourceName: 'Readable scene'}, render: {}, environment: {}, markers: []};
  const s = scenario({projectData: meta});
  assert.equal(s.c.project_load('/input/scene.prisma'), true);
  assert.equal(s.c.project_name, 'Readable scene');
  const renamed = scenario({projectData: {...meta, prisma_import: {}}});
  assert.equal(renamed.c.project_load('/input/scene.prisma'), true);
  assert.equal(renamed.c.project_name, 'scene');
  const reopened = scenario({projectData: {...meta, project: {name: 'Readable scene', tempo: 30}, prisma_import: undefined}});
  assert.equal(reopened.c.project_load('/input/native.miproject'), true);
  assert.equal(reopened.c.project_name, 'Readable scene');
});
test('Prisma workspace opens directly instead of manufacturing a second copy', () => {
  const s = scenario({prismaWorkspace: true});
  assert.equal(s.c.project_load('/input/scene.prisma'), true);
  assert.equal(s.c.project_folder, '/converted/'); assert.equal(s.count('workspace'), 0);
});
test('Prisma Save As copies first and removes only after successful native write', () => {
  const s = scenario({prismaWorkspace: true, draft: true});
  assert.equal(s.c.project_save_as(), true);
  assert.ok(s.index('prisma-copy') < s.index('write') && s.index('write') < s.index('prisma-discard'));
});
test('Failed Prisma Save As keeps the only original workspace', () => {
  for (const failure of [{copyFail: true}, {saveFail: true}]) {
    const s = scenario({prismaWorkspace: true, draft: true, ...failure});
    const before=identity(s.c);assert.equal(s.c.project_save_as(), false);preserved(s,before);
    assert.equal(s.count('prisma-discard'),0);
  }
});
test('Explicit discard removes an imported workspace, cancellation does not', () => {
  for (const answer of [1,2]) {
    const s=scenario({prismaWorkspace:true,draft:true,answers:[answer]});
    assert.equal(s.c.app_event_game_end(),answer===1);assert.equal(s.count('prisma-discard'),answer===1?1:0);
  }
});
let failures = 0;
for (const {name, run} of cases) {
  try { run(); console.log('PASS: ' + name); }
  catch (error) { failures++; console.error('FAIL: ' + name + '\n' + error.stack); }
}
console.log(`${cases.length - failures}/${cases.length} production GML project-flow scenarios passed`);
process.exitCode = failures ? 1 : 0;

