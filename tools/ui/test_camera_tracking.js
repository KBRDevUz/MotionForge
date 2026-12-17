"use strict";
// Source-level tests: evaluate the actual tracking math, then check native integration contracts.
const fs = require("node:fs"), path = require("node:path"), vm = require("node:vm");
const assert = require("node:assert/strict");
const root=path.resolve(__dirname,"../..");
const read=n=>fs.readFileSync(path.join(root,"GmProject/scripts",n,n+".gml"),"utf8");
const readFile=n=>fs.readFileSync(path.join(root,n),"utf8");
const stages=["CAM_TRACK_ENABLED","CAM_TRACK_AZIMUTH","CAM_TRACK_ELEVATION","CAM_TRACK_DISTANCE","CAM_TRACK_HEIGHT","CAM_TRACK_LOCAL"];
const vec3=(x,y,z)=>y===undefined?[x,x,x]:[x,y,z];
const sub=(a,b)=>a.map((v,i)=>v-b[i]);
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const dot=(a,b)=>a.reduce((v,c,i)=>v+c*b[i],0);
const app={}, types=Object.fromEntries(["CHARACTER","EQUIPMENT","MODEL","MODEL_PART","ITEM","BLOCK","SPECIAL_BLOCK","STRUCTURE","SCENERY","CUBE","CAMERA","AUDIO_TRACK"].map((t,i)=>[t,i]));
const values=Object.fromEntries([...stages,"LOOK_AT_TARGET","POS_TARGET","LOOK_AT_OFFSET_X","LOOK_AT_OFFSET_Y","LOOK_AT_OFFSET_Z","LOOK_AT_BLEND"].map((k,i)=>[k,i]));
const context=vm.createContext({X:0,Y:1,Z:2,app,obj_timeline:1,e_tl_type:types,e_value:values,null:null,
 instance_exists:t=>t!==null&&t!==undefined&&t.exists!==false,
 type_is_shape:t=>t===types.CUBE,
 sqrt:Math.sqrt, floor:Math.floor,clamp:(v,a,b)=>Math.min(b,Math.max(a,v)),
 dcos:a=>Math.cos(a*Math.PI/180),dsin:a=>Math.sin(a*Math.PI/180),vec3,
 vec3_sub:sub,vec3_mul:(a,v)=>a.map(x=>x*v),vec3_cross:cross,
 matrix_position:m=>m.slice(12,15),matrix_copy:m=>m.slice()});
const math=read("camera_cinematic_math");
function fn(name,source){
 const start=source.indexOf("function "+name+"("); assert(start>=0,name);
 let end=source.indexOf("{",start)+1,depth=1;
 for(;depth&&end<source.length;end++){if(source[end]==="{")depth++;if(source[end]==="}")depth--;}
 assert.equal(depth,0,name);
 return source.slice(start,end);
}
for(const n of ["camera_cinematic_angle","camera_tracking_heading","camera_tracking_pose","camera_tracking_presets","camera_tracking_valid_target","camera_tracking_target","camera_tracking_matrix","camera_cinematic_matrix"])vm.runInContext(fn(n,math),context);
const approx=(a,b)=>assert(Math.abs(a-b)<1e-7, a+" != "+b);
const vector=(a,b)=>{assert.equal(a.length,b.length);a.forEach((v,i)=>approx(v,b[i]));};
const presets=context.camera_tracking_presets();
assert.equal(presets.length,10);
const pose=context.camera_tracking_pose;
vector(Array.from(pose([0,0,0],[0,1,0],0,0,64,16).slice(12,15)),[0,-64,16]);
vector(Array.from(pose([0,0,0],[0,1,0],-90,0,64,16).slice(12,15)),[-64,0,16]);
vector(Array.from(pose([0,0,0],[0,1,0],90,0,64,16).slice(12,15)),[64,0,16]);
vector(Array.from(pose([0,0,0],[0,1,0],180,0,64,16).slice(12,15)),[0,64,16]);
vector(Array.from(pose([0,0,0],[0,1,0],0,90,64,16).slice(12,15)),[0,0,80]);
let count=0;
for(const yaw of [-180,-95,-1,0,45,90,180,359])for(const [az,el] of presets)
for(const distance of [1,64,100000])for(const offset of [-15,0,16]){
 const heading=[-Math.sin(yaw*Math.PI/180)*8,Math.cos(yaw*Math.PI/180)*8,0];
 const origin=[240,-100,12],m=pose(origin,heading,az,el,distance,offset);
 assert(m.every(Number.isFinite));
 const right=m.slice(0,3),forward=m.slice(4,7),up=m.slice(8,11),position=m.slice(12,15);
 for(const v of [right,forward,up])approx(dot(v,v),1);
 approx(dot(right,forward),0);approx(dot(right,up),0);approx(dot(forward,up),0);
 vector(cross(right,forward),up);
 const delta=sub([origin[0],origin[1],origin[2]+offset],position);
 approx(Math.hypot(...delta),distance);
 vector(delta,Array.from(forward,p=>p*distance));
 const moved=pose([origin[0]+123,origin[1]-456,origin[2]+21],heading,az,el,distance,offset);
 vector(sub(moved.slice(12,15),position),[123,-456,21]);
 count++;
}
const heading=context.camera_tracking_heading;
vector(heading([2,0,0,0,0,12,0,0]),[0,1,0]);
vector(heading([0,3,0,0,-7,0,0,0]),[-1,0,0]);
vector(heading([1,0,0,0,0,0,6,0]),[0,1,0]);
vector(heading([0,0,0,0,0,0,0,0]),[0,1,0]);
approx(context.camera_cinematic_angle(170,-170,.5),180);
vector(pose([0,0,0],[0,1,0],270,0,64,0),pose([0,0,0],[0,1,0],-90,0,64,0));
vector(pose([0,0,0],[0,1,0],0,120,0,0).slice(12,15),[0,0,1]);
const model=(kind=types.MODEL,parent=app)=>({object_index:1,type:kind,parent,value:[],matrix:[1,0,0,0,0,1,0,0,0,0,1,0,24,48,0,1]});
const parent=model(), cam=model(types.CAMERA,parent), target=model(types.CHARACTER), child=model(types.MODEL,cam);
cam.value[values.CAM_TRACK_ENABLED]=true;cam.value[values.CAM_TRACK_LOCAL]=true;cam.value[values.CAM_TRACK_DISTANCE]=64;cam.value[values.CAM_TRACK_HEIGHT]=16;cam.value[values.CAM_TRACK_AZIMUTH]=0;cam.value[values.CAM_TRACK_ELEVATION]=0;
assert.equal(context.camera_tracking_target(cam),parent);
cam.value[values.LOOK_AT_TARGET]=target;
assert.equal(context.camera_tracking_target(cam),target);
assert.equal(context.camera_tracking_valid_target(cam,child),false);
assert.equal(context.camera_tracking_valid_target(cam,cam),false);
assert.equal(context.camera_tracking_valid_target(cam,model(types.AUDIO_TRACK)),false);
target.exists=false;
assert.equal(context.camera_tracking_target(cam),parent);
cam.parent=app;cam.value[values.POS_TARGET]=parent;
assert.equal(context.camera_tracking_target(cam),parent);
vector(context.camera_cinematic_matrix(cam).slice(12,15),[24,-16,16]);
parent.matrix[12]=1234;
vector(context.camera_cinematic_matrix(cam).slice(12,15),[1234,-16,16]);
parent.matrix[4]=-1;parent.matrix[5]=0;
vector(context.camera_cinematic_matrix(cam).slice(12,15),[1298,48,16]);
cam.value[values.CAM_TRACK_LOCAL]=false;
vector(context.camera_cinematic_matrix(cam).slice(12,15),[1234,-16,16]);
cam.value[values.CAM_TRACK_ENABLED]=false;cam.value[values.LOOK_AT_TARGET]=null;
vector(context.camera_cinematic_matrix(cam),cam.matrix);
const enums=read("enums"), names=read("app_startup_lists");
for(const c of stages){assert(enums.includes(c));assert(names.includes('"'+c+'"'));assert(read("tl_value_default").includes(c));}
assert(enums.includes(stages.join(",\n\t\t")+","));
assert(names.includes(stages.map(c=>'"'+c+'"').join(",\n\t\t")));
assert.match(read("tl_update_values_batch"),/for \(var vid = e_value.CAM_TRACK_ENABLED; vid <= e_value.CAM_TRACK_LOCAL; vid\+\+\)/);
assert.match(read("tl_update_values_ease"),/vid >= e_value.CAM_TRACK_ENABLED && vid <= e_value.CAM_TRACK_LOCAL/);
assert.match(read("tl_update_matrix"),/matrix = camera_tracking_matrix\(id, trackingtarget\)/);
assert.match(read("render_update_camera"),/mat = camera_cinematic_matrix\(render_camera\)/);
assert.match(read("view_shape_camera"),/camera_cinematic_matrix\(tl\)/);
assert.match(read("view_shape_camera_frustum"),/camera_cinematic_matrix\(tl\)/);
assert.match(read("app_startup_collapse"),/collapse_register\("camera\/tracking", true\)/);
assert.match(read("tab_frame_editor_camera"),/draw_button_menu\("camera\/tracking\/target", e_menu.TIMELINE/);
assert.match(read("tl_value_is_bool"),/e_value.CAM_TRACK_ENABLED/);
assert.match(read("tl_value_is_bool"),/e_value.CAM_TRACK_LOCAL/);
assert.match(read("tl_value_default"),/e_value.CAM_TRACK_ENABLED: return false/);
assert.match(read("project_save_values"),/v < e_value.amount/);
assert.match(read("project_load_values"),/ds_list_find_index\(value_name_list/);
assert.match(read("tab_frame_editor_camera"),/cell, null, selected \? e_button.FILLED : e_button.NORMAL, null, e_anchor.LEFT/);
for(let width=32;width<=1000;width++){
 const cols=width>=300?3:width>=185?2:1,cell=Math.max(1,Math.floor((width-(cols-1)*4)/cols));
 for(let i=0;i<presets.length;i++){
  const left=(i%cols)*(cell+4);assert(left>=0&&left+cell<=width);
 }
}
const language=JSON.parse(readFile("GmProject/datafiles/Data/Languages/english.milanguage"));
assert.equal(language["camera/"]["tracking"],"Model tracking");
assert.equal(language["camera/"]["tracking/"]["front"],"Front");
console.log(count+" model pose cases and target selection, live render, keyframe and compatibility contracts passed.");
