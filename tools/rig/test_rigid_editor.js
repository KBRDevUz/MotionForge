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

// Execute the actual independent-target check and the FK zero-blend reset
// from the GML solver. This does not claim end-to-end model or GPU evidence.
const ik=read('tl_update_ik_calculate');
const helper=ik.slice(ik.indexOf('function ik_target_independent('),ik.indexOf('function ik_selection_target_valid('));
vm.runInContext(helper,state);
assert.equal(state.ik_target_independent(bone,mesh),false);
assert.equal(state.ik_target_independent(bone,bone),false);
assert.equal(state.ik_target_independent(bone,group),true);
assert.equal(state.ik_target_independent(bone,null),true);
assert.equal(state.ik_target_independent(bone,app),false);
assert.equal(state.ik_target_independent(bone,broken),false);
assert.equal(state.ik_target_independent(bone,cycle),false);
const zero=ik.slice(ik.indexOf('function tl_update_ik_calculate('),ik.indexOf('var jointpos, jointlength'))+'}';
const zeroJS=zero.replace('value[e_value.IK_TARGET] = null ||','value[e_value.IK_TARGET] == null ||');
Object.assign(state,{
  id:bone,value:[group,null,0,0],e_value:{IK_TARGET:0,IK_TARGET_ANGLE:1,IK_BLEND:2,IK_ANGLE_OFFSET:3},
  debug_show_bones:false,selected:true,ik_target_prev:group,ik_target_angle_prev:null,
  part_joints_matrix:[[1]],part_joints_pos:[[1]],part_joints_bone_matrix:[[1]],
  part_joint_bend_angle:20,update_matrix:false,array_length:a=>a.length
});
vm.runInContext(zeroJS,state);
state.tl_update_ik_calculate();
assert.equal(state.value[0],group,'FK switch preserves the animation target');
assert.equal(state.part_joints_matrix.length,0);
assert.equal(state.part_joint_bend_angle,0);
assert.equal(state.update_matrix,true);
assert.match(read('tl_update_matrix'),/hasik = \(value\[e_value.IK_BLEND\] > 0/);
assert.match(read('tl_update_transform'),/poseik = \(posetl.value\[e_value.IK_BLEND\] > 0/);
assert.match(read('tab_frame_editor_ik'),/action_tl_frame_ik_blend\(0, false\)/);
assert.match(read('tab_frame_editor_ik'),/action_tl_frame_ik_blend\(100, false\)/);
console.log('PASS: actual IK target hierarchy guard and zero-blend FK reset (component)');
