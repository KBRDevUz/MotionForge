// Execute the actual GML persistence and settings bounds with JSON I/O stubbed.
// This is a component test, not an editor GPU or cloth simulation test.
'use strict';
const assert=require('node:assert/strict'), fs=require('node:fs'), path=require('node:path'),vm=require('node:vm');
const root=path.resolve(__dirname,'../../GmProject/scripts');
const read=name=>fs.readFileSync(path.join(root,name,name+'.gml'),'utf8');
let saved={};
const state={
  app:{setting_physics_bake_frames:120},
  clamp:(v,a,b)=>Math.min(b,Math.max(a,v)),round:Math.round,
  array_length:a=>a.length, ds_map_valid:v=>v!==null&&typeof v==='object',
  value_get_real:(v,d)=>typeof v==='number'&&Number.isFinite(v)?v:d,
  value_get_string:(v,d)=>typeof v==='string'?v:d,
  json_save_object_start:name=>{saved[name]={};},
  json_save_var:(name,value)=>{saved.physics[name]=value;},
  json_string_encode:v=>v,json_save_object_done:()=>{}
};
vm.createContext(state);
for(const script of ['physics_timeline_init','physics_setting_clamp','physics_timeline_save','physics_timeline_load']){
  vm.runInContext(read(script).replace(/\[\?/g,'['),state,{filename:script+'.gml'});
}
state.physics_timeline_init();
assert.equal(state.physics_settings.length,18);
state.physics_timeline_save();
assert.deepEqual(saved,{},'Unchanged projects do not add new physics data');
state.app.setting_physics_bake_frames=240;
state.physics_timeline_init();assert.equal(state.physics_settings[10],240);
state.physics_timeline_load({});assert.equal(state.physics_settings[10],120,'Old projects must not inherit new user defaults');
state.physics_timeline_init();state.physics_timeline_save();
assert.equal(saved.physics.frames,240);
state.physics_timeline_load(saved);assert.equal(state.physics_settings[10],240);
state.app.setting_physics_bake_frames=120;
state.physics_timeline_load({physics:{mode:1,link:'anchor',mass:10}});
assert.equal(state.physics_settings[2],10);
assert.equal(state.physics_settings[12],1);
assert.equal(state.physics_settings[13],1);
assert.equal(state.physics_settings[14],0);
assert.deepEqual(Array.from(state.physics_settings.slice(15)),[0,0,0]);
const values=[0.2,0.4,1,3,-5,12];
for(let i=0;i<values.length;i++)state.physics_settings[12+i]=state.physics_setting_clamp(12+i,values[i]);
state.physics_timeline_save();
assert.deepEqual([saved.physics.joint_stiffness,saved.physics.joint_damping,saved.physics.collide_connected,saved.physics.wind_x,saved.physics.wind_y,saved.physics.wind_z],values);
const snapshot=JSON.parse(JSON.stringify(saved));
state.physics_timeline_init();
state.physics_timeline_load(snapshot);
assert.deepEqual(Array.from(state.physics_settings.slice(12)),values);
assert.equal(state.physics_link,'anchor');
assert.equal(state.physics_setting_clamp(12,5),1);
assert.equal(state.physics_setting_clamp(13,-1),0);
assert.equal(state.physics_setting_clamp(14,1.9),1);
assert.equal(state.physics_setting_clamp(17,100001),10000);
const ui=read('tab_timeline_editor_physics'),request=read('physics_bake_request'),action=read('action_tl_physics_value');
assert.match(ui,/axis_edit = 14[\s\S]*action_tl_physics_value/);
assert.match(ui,/var i = 15; i <= 17[\s\S]*action_tl_physics_value/);
assert.match(request,/settings\[15\], settings\[16\], settings\[17\]/);
assert.match(request,/settings\[12\][\s\S]*settings\[13\][\s\S]*settings\[14\]/);
assert.match(action,/history_save_var_start\(action_tl_physics_value/);
assert.match(action,/index > 17/);
// Execute the actual SDK profile mutation and both history directions.
const sdkSource=read('plugin_sdk');
const start=sdkSource.indexOf('function action_plugin_sdk_physics(');
assert.ok(start>=0);
let end=sdkSource.indexOf('{',start)+1, depth=1;
for(;depth&&end<sdkSource.length;++end){if(sdkSource[end]==='{')depth++;else if(sdkSource[end]==='}')depth--;}
state.history_undo=false;state.history_redo=false;state.history_data=null;
const timeline={physics_settings:Array.from(state.physics_settings)};
timeline.physics_settings[11]=23;
Object.assign(state,{
  history_set:()=>state.history_data={},save_id_get:()=>1,save_id_find:()=>timeline,
  array_copy_1d:a=>Array.from(a),instance_exists:o=>!!o,app_update_tl_edit:()=>{},project_update_counts:()=>{}
});
vm.runInContext(sdkSource.slice(start,end),state);
const old=timeline.physics_settings.slice();
state.action_plugin_sdk_physics(timeline,[1,1,8,0.6,0.5,0.05,0,0,0,1,120]);
assert.equal(timeline.physics_settings[2],8);
assert.deepEqual(timeline.physics_settings.slice(11),old.slice(11));
state.history_undo=true;state.action_plugin_sdk_physics();
assert.deepEqual(timeline.physics_settings,old);
state.history_undo=false;state.history_redo=true;state.action_plugin_sdk_physics();
assert.equal(timeline.physics_settings[2],8);
assert.deepEqual(timeline.physics_settings.slice(11),old.slice(11));
console.log('PASS: editor physics settings old/new persistence, limits, bake and SDK6 profile Undo/Redo preservation');
