"use strict";
// Evaluate production GML math and geometry functions in a mock renderer.
const fs=require("node:fs"),path=require("node:path"),vm=require("node:vm"),assert=require("node:assert/strict");
const root=path.resolve(__dirname,"../..");
const read=n=>fs.readFileSync(path.join(root,"GmProject/scripts",n,n+".gml"),"utf8");
function extract(name,src){
 const start=src.indexOf("function "+name+"(");assert(start>=0,name);
 let j=src.indexOf("{",start)+1,depth=1;
 while(depth&&j<src.length){if(src[j]==="{")depth++;if(src[j]==="}")depth--;j++;}
 assert.equal(depth,0,name);return src.slice(start,j).replace(/\bmod\b/g,"%");
}
const code=read("temp_update_shape"),mesh=[];
const clamp=(x,a,b)=>Math.min(b,Math.max(a,x));
const context=vm.createContext({pi:Math.PI,sin:Math.sin,cos:Math.cos,round:Math.round,min:Math.min,max:Math.max,ceil:Math.ceil,floor:Math.floor,clamp,lerp:(a,b,t)=>a+(b-a)*t,X:0,Y:1,Z:2,
 e_shape_type:{TORUS:5,CAPSULE:6},vec3:(...a)=>a,vec3_normalize:a=>{let l=Math.hypot(...a);return a.map(x=>x/l)},
 vbuffer_start:()=>{mesh.length=0},vbuffer_done:()=>mesh.length,vertex_add_real:(...x)=>mesh.push(x)});
for(const n of ["shape_profile_point","vbuffer_create_profile","shape_profile_triangle","shape_profile_vertex"]){
  let src=extract(n,code).replace(/profile = e_shape_type.TORUS/g,"profile === e_shape_type.TORUS");
  vm.runInContext(src,context);
}
let cases=0,vertices=0;
for(const profile of [5,6])for(const ratio of [.05,.3,.48,.9])for(const detail of [8,12,24,32,64,128])for(const smooth of [true,false])for(const invert of [true,false]){
 context.vbuffer_create_profile(profile,8,[0,0],[1,1],detail,smooth,invert,ratio);
 assert(mesh.length>0&&mesh.length%3===0&&mesh.length<=128*64*6);
 for(const v of mesh){
   assert(v.every(Number.isFinite));
   assert(v.slice(0,3).every(x=>Math.abs(x)<=8.000001));
   assert(Math.abs(Math.hypot(...v.slice(3,6))-1)<1e-9);
   assert(v.slice(6).every(x=>x>=0&&x<=1));
 }
 for(let j=0;j<mesh.length;j+=3){
   const [a,b,c]=mesh.slice(j,j+3),u=b.slice(0,3).map((x,i)=>x-a[i]),v=c.slice(0,3).map((x,i)=>x-a[i]);
   const cross=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]];
   assert(Math.hypot(...cross)>1e-12,"degenerate triangle");
   const norm=[0,1,2].map(i=>a[i+3]+b[i+3]+c[i+3]);
   assert(cross.reduce((s,x,i)=>s+x*norm[i],0)>0,"winding and normal disagree");
 }
 vertices+=mesh.length;cases++;
}
vm.runInContext(extract("recent_grid_layout",read("draw_recent")),context);
let grids=0;
for(const w of [120,150,180,192,240,320,480,640,800,1024,1920])for(const h of [40,100,174,250,360,600])for(const count of [0,1,2,5,15,99]){
 const [cols,cw,ch,gap,aw,total]=context.recent_grid_layout(w,h,count);
 assert(cols>=1&&cw>0&&cols*cw+(cols-1)*gap<=aw&&aw<=w);
 assert(total>=0&&(total<=h||aw<=w-16));assert(ch===174);grids++;
}
vm.runInContext(extract("material_preset_values",read("tab_frame_editor_material")),context);
const presets=context.material_preset_values();assert.equal(presets.length,6);assert(presets.every(p=>p.length===4&&p.every(x=>x>=0&&x<=1)));assert(presets[1][0]<1&&presets[1][1]<.1);
const material=extract("action_material_preset",read("tab_frame_editor_material"));assert.match(material,/tl_value_set_start/);assert.match(material,/tl_value_set_done/);assert.doesNotMatch(material,/TEXTURE_OBJ|TEXTURE_MATERIAL_OBJ|TEXTURE_NORMAL_OBJ/);
const curve=read("tab_frame_editor_keyframe");assert.doesNotMatch(curve,/action_tl_edit_curve|motionforge_curve_editor/);assert.match(curve,/draw_bezier_graph/);assert.match(curve,/compactcurve/);assert.doesNotMatch(curve,/TRANSITION\] = "bezier" && setting_advanced_mode/);
assert.match(read("tl_update_values"),/ease_bezier_curve/);
for(const file of ["project_load_template","project_save_template"])for(const field of ["mf_profile","mf_profile_ratio"])assert(read(file).includes(field),file);
assert.match(read("temp_copy"),/to\.shape_profile_ratio = shape_profile_ratio/);
assert.doesNotMatch(read("draw_recent"),/project_load\(item.filename\)/);
assert.equal((read("draw_recent").match(/action_toolbar_open\(item.filename\)/g)||[]).length,3);
for(const file of ["action_toolbar_new","action_toolbar_open","action_setting_home_screen","app_event_game_end"])assert(read(file).includes("motionforge_confirm_changes"));
console.log(`${cases} native parametric mesh variants, ${vertices} emitted vertices, ${grids} compact home grids; material, curve and persistence contracts passed.`);

const shapePicker=read("bench_draw_settings_shape");
for(const generator of ["cube","sphere","cone","cylinder","surface","profile"])assert(shapePicker.includes("vbuffer_create_"+generator+"("));
assert.match(shapePicker,/surface_exists\(bench_settings.shape_thumbnail_surfaces\[i\]\)/);
assert.match(shapePicker,/render_world_shape\(shape_base_template\(i\), vbuf/);
assert.match(shapePicker,/vbuffer_destroy\(vbuf\)/);
assert.match(read("sortlist_draw"),/draw_surface_ext\(thumbnails\[value\]/);
const pivot=extract("view_control_move_pivot",read("view_control_move"));
assert.match(pivot,/action_tl_rotpoint_all\(target, 0, view_control_history_started\)/);
assert.doesNotMatch(pivot,/tl_value_set|action_tl_frame_pos/);
assert.match(read("view_update_gizmos"),/view_control_move_pivot\(view\)/);
assert.doesNotMatch(read("tab_timeline_header"),/action_tl_edit_curve/);
assert.match(read("tab_timeline_header"),/action_tl_frame_transition\("bezier"\)/);
console.log("Native shape thumbnail, rotation-point tool and original curve routing source contracts passed.");

// Run the exact GLSL extinction math against numerical integration, not a second substitute implementation.
const fogSource=fs.readFileSync(path.join(root,"GmProject/shaders/common_effect/common_effect.fsh"),"utf8");
const fogContext=vm.createContext({min:Math.min,max:Math.max,exp:Math.exp,clamp});
for(const name of ["mfFogMeanDensity","mfFogExtinction"]){
 let i=fogSource.indexOf("float "+name+"(");assert(i>=0);
 let j=fogSource.indexOf("{",i)+1,depth=1;
 while(depth&&j<fogSource.length){if(fogSource[j]==="{")depth++;if(fogSource[j]==="}")depth--;j++;}
 let code=fogSource.slice(i,j).replace(/^float /,"function ").replace(/float (\w+)(?=[,)])/g,"$1").replace(/float (\w+) =/g,"let $1 =");
 vm.runInContext(code,fogContext);
}
let fogCases=0;
for(const falloff of [10,80,1000])for(const z0 of [-1000,-50,0,50,120,1000])for(const z1 of [-1000,-50,0,50,120,1000]){
 const mean=fogContext.mfFogMeanDensity(z0,z1,falloff);
 let expected=0;for(let i=0;i<10000;i++)expected+=Math.exp(-Math.max(0,z0+(z1-z0)*(i+.5)/10000)/falloff)/10000;
 assert(Math.abs(mean-expected)<1e-5);assert(mean>=0&&mean<=1);
 assert(Math.abs(mean-fogContext.mfFogMeanDensity(z1,z0,falloff))<1e-10);
 let prior=0;for(const d of [0,1,10,100,1000,10000]){
  const v=fogContext.mfFogExtinction(d,mean,1000,1);assert(v>=prior&&v<=1);prior=v;fogCases++;
 }
}
assert(Math.abs(fogContext.mfFogExtinction(1000,1,1000,1)-.98)<1e-6);
for(const file of ["project_save_environment","project_load_environment","project_reset_environment"])assert(read(file).includes("fog_physical"));
for(const file of ["render_world_ground","render_world_tl","render_world_tl_reset","shader_use","render_world_sky_clouds"])assert(read(file).includes("fog_shader_mode("));
console.log(fogCases+" atmospheric extinction cases against analytic/numerical integration; native mode and persistence source wiring passed.");
