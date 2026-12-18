// Scope: real GML hierarchy lookup and source wiring, not a rigged-model
// viewport or skinned-weight end-to-end qualification.
'use strict';
const assert=require('node:assert/strict'), fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const read=n=>fs.readFileSync(path.resolve(__dirname,'../../GmProject/scripts',n,n+'.gml'),'utf8');
const inspector=read('tab_timeline_editor_info');
const root=inspector.slice(inspector.indexOf('function rigid_bone_root('))
    .replace('tl = null || tl = app','tl === null || tl === app');
const app={};
const state=vm.createContext({app,instance_exists:x=>!!x&&!x.deleted});
vm.runInContext(root,state);
const group={parent:app},bone={rig_bone:true,parent:group};
const child={rig_bone:true,parent:bone},mesh={parent:child};
assert.equal(state.rigid_bone_root(mesh),bone);
assert.equal(state.rigid_bone_root(child),bone);
assert.equal(state.rigid_bone_root(group),null);
assert.equal(state.rigid_bone_root(null),null);
const broken={rig_bone:true,parent:null,deleted:true};
assert.equal(state.rigid_bone_root(broken),null);
const cycle={};cycle.parent=cycle;
assert.equal(state.rigid_bone_root(cycle),null);
const create=read('action_tl_folder');
assert.match(create,/folder_rig_kind = rigkind/);
assert.match(create,/folder_rig_parent = rigkind = 2/);
assert.match(create,/tl_set_parent\(save_id_find\(hobj.folder_rig_parent\)\)/);
assert.match(create,/action_tl_parent\(tl, 0, hobj\)/);
assert.match(inspector,/action_tl_folder\(1\)/);
assert.match(inspector,/action_tl_folder\(2\)/);
assert.match(read('tl_copy'),/to.rig_bone = rig_bone/);
assert.match(read('project_save_timeline'),/json_save_var_bool\("rig_bone", true\)/);
assert.match(read('project_load_timeline'),/rig_bone = \(type = e_tl_type.FOLDER/);
assert.match(read('view_update_gizmos'),/rigid_bone_root\(joint\)/);
assert.match(read('view_update'),/action_tl_select_single\(nearest\)/);
console.log('PASS: rigid bone hierarchy lookup and native timeline/save/load/history/viewport wiring (component)');
