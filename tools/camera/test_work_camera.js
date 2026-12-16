// Production GML camera regressions; this is source-level logic, not a Windows UI test.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const root = path.resolve(__dirname, '../..');
const code = name => fs.readFileSync(path.join(root,'GmProject/scripts',name,name+'.gml'),'utf8');
let cursor=[100,100], focus=true, warp=true, updates=0;
const c=vm.createContext({
  window_has_focus:()=>focus, display_mouse_get_x:()=>cursor[0], display_mouse_get_y:()=>cursor[1],
  display_mouse_set:(x,y)=>{ if(warp)cursor=[x,y]; }, mouse_right_pressed:false, mouse_left_pressed:false,
  setting_look_sensitivity:1, clamp:(x,a,b)=>Math.max(a,Math.min(b,x)), abs:Math.abs, max:Math.max,
  cam_work_angle_xy:0, cam_work_angle_z:0, cam_work_angle_look_xy:0, cam_work_angle_look_z:0,
  cam_work_angle_goal_xy:0, cam_work_angle_goal_z:0, cam_work_angle_goal_look_xy:0, cam_work_angle_goal_look_z:0,
  pitch_limit:89, keybinds:[{pressed:false}], e_keybind:{CAM_RESET:0}, camera_work_set_from:()=>updates++,
  camera_work_reset:()=>{}, cam_work_jump:false, cam_work_zoom:100, cam_work_zoom_goal:100,delta:1,
  cam_work_focus:[10,20,30],cam_work_focus_last:[10,20,30],cam_work_focus_tl:null,tl_focus:{world_pos:[100,100,100]},
  X:0,Y:1,Z:2,point3D_copy:p=>p.slice(),instance_exists:()=>true,camera_work_set_angle:()=>{throw Error('Uncommanded focus change');}
});
vm.runInContext(code('camera_control_rotate').replaceAll('mx = 0 && my = 0','mx == 0 && my == 0'),c);
vm.runInContext(code('app_update_work_camera'),c);
function tick(anchor) { c.camera_control_rotate(null,anchor[0],anchor[1],true); return cursor.slice(); }
let anchor=[100,100];
for(let i=0;i<20;i++) anchor=tick(anchor);
assert.equal(c.cam_work_angle_xy,0); assert.equal(updates,0);
cursor=[112,108]; anchor=tick(anchor);
assert.equal(c.cam_work_angle_xy,-3); assert.equal(c.cam_work_angle_z,2);
const angle=c.cam_work_angle_xy;
cursor=[3000,4000]; anchor=tick(anchor); assert.equal(c.cam_work_angle_xy,angle);
focus=false; cursor=[110,110]; anchor=tick(anchor); assert.equal(c.cam_work_angle_xy,angle);
focus=true; warp=false; cursor=[115,115]; anchor=tick(anchor);
const after=c.cam_work_angle_xy;
for(let i=0;i<30;i++) anchor=tick(anchor);
assert.equal(c.cam_work_angle_xy,after,'failed warp cannot replay the same pointer delta');
for(let i=0;i<15;i++){c.tl_focus.world_pos=[i*100,0,4];c.app_update_work_camera();}
assert.deepEqual(c.cam_work_focus,[10,20,30],'selected/animated object cannot steer camera');
const view=code('view_update');
assert.ok(view.includes('view_click_right && mouse_right') && view.includes('!view_click_right && mouse_left'));
assert.ok(view.indexOf('!window_has_focus())') < view.indexOf('camera_control_rotate(cam, view_click_x'));
assert.ok(!view.includes('if (!setting_camera_lock_mouse)'));
console.log('Work-camera idle, drag, warp failure, focus loss, and selection stability checks passed');
