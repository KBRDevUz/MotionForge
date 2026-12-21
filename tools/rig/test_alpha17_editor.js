'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const root=path.resolve(__dirname,'../..'),read=p=>fs.readFileSync(path.join(root,p),'utf8');
const script=n=>read('GmProject/scripts/'+n+'/'+n+'.gml');
function extract(src,name){
 const start=src.indexOf('function '+name+'(');assert(start>=0,name);
 let end=src.indexOf('{',start)+1,depth=1;
 while(depth&&end<src.length){if(src[end]==='{')depth++;else if(src[end]==='}')depth--;end++;}
 assert.equal(depth,0,name);return src.slice(start,end);
}
const identity=[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1];
const axisAngle=(a,c)=>{
 const [x,y,z]=a,s=Math.sqrt(Math.max(0,1-c*c)),t=1-c;
 return [x*x+(1-x*x)*c,x*y*t+z*s,z*x*t-y*s,0,x*y*t-z*s,y*y+(1-y*y)*c,y*z*t+x*s,0,z*x*t+y*s,y*z*t-x*s,z*z+(1-z*z)*c,0,0,0,0,1];
};
const env={MAT_IDENTITY:identity,matrix_copy:m=>Array.from(m),sqrt:Math.sqrt,max:Math.max,abs:Math.abs,
 vec3:(...v)=>v,vec3_mul:(v,k)=>v.map(x=>x*k),arccos:Math.acos,cos:Math.cos,clamp:(x,a,b)=>Math.min(b,Math.max(a,x)),matrix_create_axis_angle:axisAngle};
vm.createContext(env);
vm.runInContext(extract(script('tl_update_ik_calculate'),'rig_blend_rotation'),env);
vm.runInContext(extract(script('tl_update_matrix'),'rig_matrix_invertible'),env);
const almost=(a,b,e=1e-7)=>assert(Math.abs(a-b)<e,`${a} != ${b}`);
let cases=0;
for(const raw of [[1,0,0],[0,1,0],[0,0,1],[1,2,3],[-2,1,4]]){
 const axis=raw.map(x=>x/Math.hypot(...raw));
 for(const theta of [0,.0001,.1,.9,1.57,2.1,Math.PI-.000001,Math.PI]){
  const mat=axisAngle(axis,Math.cos(theta));
  for(const blend of [0,.001,.05,.2,.5,.7,.999,1]){
   const actual=env.rig_blend_rotation(mat,blend);
   assert(actual.every(Number.isFinite));assert(env.rig_matrix_invertible(actual));
   for(const i of [0,4,8])almost(Math.hypot(actual[i],actual[i+1],actual[i+2]),1);
   const trace=actual[0]+actual[5]+actual[10];almost(trace,1+2*Math.cos(theta*blend),1e-6);
   if(theta<Math.PI-.00001)actual.forEach((v,i)=>almost(v,axisAngle(axis,Math.cos(theta*blend))[i],1e-5));
   cases++;
  }
 }
}
assert(!env.rig_matrix_invertible(identity.map((v,i)=>i===0?0:v)));
assert(!env.rig_matrix_invertible(identity.map((v,i)=>i===0?NaN:v)));
assert(!script('tl_update_ik_calculate').includes('lerp(jointpos[2][i], endpos[i], value[e_value.IK_BLEND])'));
const matrix=script('tl_update_matrix');
assert(matrix.indexOf('value_inherit[e_value.BEND_ANGLE_X] = value[e_value.BEND_ANGLE_X]')<matrix.indexOf('var bendik = matrix_rotation_global'));
assert(matrix.includes('rig_matrix_invertible(value[e_value.BEND_IK_TARGET].matrix)'));
console.log(cases+' FK/IK shortest-rotation numerical cases; singular matrix and bend constraint ordering guards passed.');

// Execute production helpers (translate only GML equality and list access).
const bend=script('tab_frame_editor_bend'),rig=script('app_update_keyboard');
const sb={instance_exists:x=>!!x&&!x.deleted,e_tl_type:{MODEL_PART:1,MODEL:2,CHARACTER:3},
 e_value_type:{TRANSFORM_BEND:0,TRANSFORM_POS:1,TRANSFORM_ROT:2,TRANSFORM_SCA:3},X:0,Y:1,Z:2,
 ds_list_size:x=>x.length,abs:Math.abs,is_real:Number.isFinite,app:{},obj_timeline:77};
vm.createContext(sb);
const translate=x=>x.replace(/\[\|/g,'[').replace(/(?<![!<>=]) = (?![=])/g,' === ');
vm.runInContext(translate(extract(bend,'bend_timeline_supported')).replace('tl === null','tl === null'),sb);
// Assignment-bearing helpers require deliberate GML comparison conversion.
vm.runInContext(extract(bend,'bend_model_root').replace('tl = null','tl === null'),sb);
vm.runInContext(extract(bend,'bend_first_joint').replace(/\[\|/g,'[').replace('root = null || root.part_list = null','root === null || root.part_list === null'),sb);
const part=(axes,lock=false)=>({type:1,model_part:{bend_part:1,bend_axis:axes},value_type:[true,true,true,true],lock});
const locked=part([true,false,false],true),good=part([false,true,false]),rigid=part([false,false,false]);
const model={type:2,part_list:[locked,rigid,good]};
assert.equal(sb.bend_timeline_supported(good),true);assert.equal(sb.bend_timeline_supported(rigid),false);
assert.equal(sb.bend_timeline_supported(null),false);assert.equal(sb.bend_first_joint(model),good);
assert.equal(sb.bend_first_joint({type:2,part_list:[locked,rigid]}),null);
assert(bend.indexOf('tab_bend_handle_size()\n    if (!bend_timeline_supported')>=0);
assert(script('view_update_gizmos').includes('bend_timeline_supported(tl_edit) && (setting_tool_bend || setting_tool_transform)'));
assert(script('settings_load').includes('setting_bend_gizmo_size), .25, 4)'));
assert(rig.includes('tl_value_set_start(rig_workspace_apply_pose,false)')&&rig.includes('tl_value_set_start(rig_workspace_apply_ik,false)'));
assert(rig.includes('ik_target_independent(joint,parent)')&&rig.includes('rig_workspace_playhead_editable()'));
assert(script('tab_timeline_editor_info').includes('action_rig_workspace()'));
assert(script('tab_properties_library').includes('action_character_studio()'));
assert(script('toolbar_draw').includes('action_character_studio()'));
console.log('Root-to-bend-joint selection, editable channels, native history, Character Studio and Bone Editor entrypoints passed (component/source).');
