/* Execute the production GML planning functions in a small JS harness.
   Engine objects/history are mocked: this tests preflight, not native rendering or history replay. */
"use strict";
const fs=require("node:fs"),path=require("node:path"),assert=require("node:assert/strict"),vm=require("node:vm");
const root=path.resolve(__dirname,"../..");
const source=fs.readFileSync(path.join(root,"GmProject/scripts/plugin_sdk/plugin_sdk.gml"),"utf8");
const clampSource=fs.readFileSync(path.join(root,"GmProject/scripts/physics_setting_clamp/physics_setting_clamp.gml"),"utf8");
function fn(name,src=source) {
    const start=src.indexOf("function "+name+"(");assert.ok(start>=0);
    const open=src.indexOf("{",start);let depth=1,end=open+1;
    while(depth){if(src[end]==="{")depth++;else if(src[end]==="}")depth--;end++;}
    return src.slice(start,end).replace(/\[\|/g,"[").replace(/\[\?/g,"[");
}
const nativeNames=[...new Set([...source.matchAll(/e_value\.([A-Z][A-Z0-9_]*)/g)].map(x=>x[1]))];
const val=Object.fromEntries(nativeNames.map((n,i)=>[n,i]));val.amount=nativeNames.length;
const flags=Object.fromEntries([...new Set([...source.matchAll(/e_value_type\.([A-Z][A-Z0-9_]*)/g)].map(x=>x[1]))].map(x=>[x,x]));
const types={CAMERA:1,CAMERA_EFFECT:2,MODEL:3,ENVIRONMENT:4,AUDIO_TRACK:5};
const effects=Object.fromEntries([...new Set([...source.matchAll(/e_cam_fx\.([A-Z][A-Z0-9_]*)/g)].map(x=>x[1]))].map(x=>[x,x]));
let plan=null;const state={e_value:val,e_value_type:flags,e_tl_type:types,e_cam_fx:effects,app:{tl_edit_amount:1,project_tempo:24},instance_exists:x=>!!x,physics_timeline_eligible:x=>!!x.eligible,ds_list_size:x=>x.length,ds_list_valid:Array.isArray,is_real:x=>typeof x==="number"&&Number.isFinite(x),array_length:x=>x.length,array_contains:(x,k)=>x.includes(k),array_add:(x,k)=>x.push(k),array_copy_1d:x=>x.slice(),max:Math.max,min:Math.min,round:Math.round,floor:Math.floor,clamp:(x,a,b)=>Math.max(a,Math.min(b,x)),tl_value_clamp:(k,x)=>x,tl_value_get_save_id:(k,x)=>x,action_plugin_sdk_clip:(tl,pos,rows,before)=>{plan={pos,rows,before}},action_plugin_sdk_physics:(tl,settings)=>{plan={settings}},action_plugin_sdk_audio:(tl,pos,before,after)=>{plan={pos,before,after}},action_plugin_sdk_render:(fields,before,after)=>{plan={fields,before,after}}};
vm.createContext(state);
vm.runInContext(["plugin_sdk_channel","plugin_sdk_effect","plugin_sdk_context","plugin_sdk_has_keys","plugin_sdk_apply","plugin_sdk_audio_key","plugin_sdk_audio_apply","plugin_sdk_render_read","plugin_sdk_render_write","plugin_sdk_render_value_valid","plugin_sdk_render_apply"].map(n=>fn(n)).join("\n")+fn("physics_setting_clamp",clampSource),state);
const track=(type=types.MODEL)=>({type,selected:true,lock:false,value_type:Object.fromEntries(Object.keys(flags).map(k=>[k,true])),value:Array(val.amount).fill(null),keyframe_list:[],eligible:true});
const clip=(target,channels,frames,effect="")=>({target,channels,frames,effect,transition:"linear"});
let n=0;
function ok(tl,c,start=10){plan=null;assert.equal(state.plugin_sdk_apply(tl,c,start),"");assert.ok(plan);n++;return plan;}
function no(tl,c,start=10){plan=null;assert.notEqual(state.plugin_sdk_apply(tl,c,start),"");assert.equal(plan,null);n++;}
const t=track();t.value[val.POS_X]=5;t.value[val.SCA_Z]=2;
const c=clip("timeline",["position.x","scale.z"],[[0,0,1],[24,10,.5]]);
let result=ok(t,c);
assert.equal(result.pos[0],10);assert.equal(result.pos[1],34);assert.equal(result.rows[1][val.POS_X],15);assert.equal(result.rows[1][val.SCA_Z],1);
t.keyframe_list=[{position:15}];no(t,c);t.keyframe_list=[{position:34}];no(t,c);t.keyframe_list=[{position:35}];ok(t,c);
t.lock=true;no(t,c);t.lock=false;state.app.tl_edit_amount=2;no(t,c);state.app.tl_edit_amount=1;
t.value[val.POS_TARGET]=1;no(t,c);t.value[val.POS_TARGET]=null;
t.value_type.TRANSFORM_SCA=false;no(t,c);t.value_type.TRANSFORM_SCA=true;
no(t,clip("timeline",["position.x"],[[1,0]]));
no(t,clip("timeline",["position.x"],[[0,0],[0,1]]));
no(t,clip("timeline",["position.x"],[[0,0],[3601,1]]));
no(t,clip("timeline",["position.x"],[[0,0]],"wrong"));
no(t,clip("timeline",["position.x"],[[0,0]]),1000001);
const cam=track(types.CAMERA);cam.value[val.CAM_FOV]=45;
ok(cam,clip("camera",["fov"],[[0,60]]));
no(cam,clip("timeline",["position.x"],[[0,0]]));
cam.value[val.CAM_ROTATE]=true;no(cam,clip("camera",["position.x"],[[0,0]]));
const fx=track(types.CAMERA_EFFECT);fx.camera_effect_type=effects.DOF;
ok(fx,clip("camera-effect",["depth","blur"],[[0,64,.02]],"dof"));
no(fx,clip("camera-effect",["intensity"],[[0,1]],"bloom"));
no(fx,clip("camera",["fov"],[[0,50]]));
const body=track();const profile=[1,1,1,.8,.5,.05,0,0,0,1,120];
ok(body,{target:"physics",settings:profile});
no(body,{target:"physics",settings:profile.slice(0,10)});
const oversized=profile.slice();oversized[10]=900;no(body,{target:"physics",settings:oversized});
const invalid=profile.slice();invalid[2]=0;no(body,{target:"physics",settings:invalid});
body.eligible=false;no(body,{target:"physics",settings:profile});
const env=track(types.ENVIRONMENT);
ok(env,clip("environment",["fog.enabled","sky.color"],[[0,1,0xB0B0B0],[50,0,0xffffff]]));
no(env,clip("camera",["fov"],[[0,45]]));
const audio=track(types.AUDIO_TRACK);
const key={selected:true,position:10,value:Array(val.amount).fill(null)};
key.value[val.SOUND_OBJ]=100;key.value[val.SOUND_VOLUME]=1;key.value[val.SOUND_PITCH]=1;
audio.keyframe_select=key;audio.keyframe_select_amount=1;audio.keyframe_list=[key];
assert.equal(state.plugin_sdk_context(audio),"audio");
for(const [settings,yes] of [[[["volume",.4]],true],[[["pitch",1.8]],true],[[["pitch",2.1]],false],[[["volume",.4],["volume",.2]],false],[[["sound","x"]],false]]) {
  plan=null;assert.equal(state.plugin_sdk_audio_apply(audio,{settings})==="",yes);assert.equal(!!plan,yes);n++;
}
audio.keyframe_select_amount=2;
assert.notEqual(state.plugin_sdk_audio_apply(audio,{settings:[["pitch",1.2]]}),"");n++;
console.log(n+" production GML clip/physics/audio preflight scenarios passed (mocked engine)");

// Cross-check every public channel against the production native dispatcher and C++ rule table.
const contract=JSON.parse(fs.readFileSync(path.join(root,"docs/sdk/channels.json"),"utf8"));
const header=fs.readFileSync(path.join(root,"CppProject/Plugins/PluginContract.hpp"),"utf8");
for(const r of contract.channels){
    const tr=track(r.target==="camera"?types.CAMERA:r.target==="camera-effect"?types.CAMERA_EFFECT:r.target==="environment"?types.ENVIRONMENT:types.MODEL);
    if(r.effect) tr.camera_effect_type=effects[r.effect.toUpperCase().replaceAll("-","_")];
    const found=state.plugin_sdk_channel(tr,r.target,r.effect||"",r.name);
    assert.ok(found, r.target+":"+r.effect+":"+r.name);
    assert.equal(found[0],val[r.native]);
    assert.equal(found[1],r.mode==="offset"?1:r.mode==="multiply"?2:0);
    const expected=JSON.stringify([r.target,r.effect||"",r.name,r.minimum,r.maximum,r.mode==="color",r.integral]).slice(1,-1);
    assert.ok(header.includes("{"+expected+"}"),"C++ rule drift: "+r.name);
}
console.log(contract.channels.length+" public channel mappings match native GML and C++ contract");

for(const r of contract.render){
    state[r.native]=r.minimum;
    assert.equal(state.plugin_sdk_render_read(r.name),r.minimum);
    state.plugin_sdk_render_write(r.name,r.maximum);
    assert.equal(state[r.native],r.maximum);
}
for(const [settings,yes] of [[[["exposure",1]],true],[[["gamma",1],["water_wave_detail",4]],true],[[["gamma",1],["gamma",2]],false],[[["unknown",1]],false],[[["exposure","x"]],false],[[["material_maps",.5]],false],[[["gamma",999]],false]]) {
    plan=null;assert.equal(state.plugin_sdk_render_apply({settings})==="",yes);assert.equal(!!plan,yes);
}
console.log(contract.render.length+" render field read/write mappings and 7 preflight cases passed (mocked engine)");


const baseTheme={name:"custom"},darkTheme={name:"dark"},lightTheme={name:"light"};
Object.assign(state,{sdk_ui_palette:[],sdk_ui_base_theme:null,setting_theme:baseTheme,theme_darker:darkTheme,theme_light:lightTheme,interface_update_instant:()=>{},interface_update_accent:()=>{}});
vm.runInContext(["plugin_sdk_ui_overlay","plugin_sdk_ui_release","plugin_sdk_ui_base_name","plugin_sdk_ui_activate"].map(n=>fn(n)).join("\n"),state);
const palette=[1,1,...Array(12).fill(0x112233)];
assert.equal(state.plugin_sdk_ui_activate({palette}),"");
assert.equal(state.setting_theme,darkTheme);assert.equal(state.c_accent,0x112233);
assert.equal(state.plugin_sdk_ui_base_name(),"custom");
assert.notEqual(state.plugin_sdk_ui_activate({palette:[1,1]}),"");
assert.equal(state.sdk_ui_palette.length,14);
assert.equal(state.plugin_sdk_ui_activate({palette:[0,2,...Array(12).fill(0x445566)]}),"");
assert.equal(state.setting_theme,lightTheme);assert.equal(state.plugin_sdk_ui_base_name(),"custom");
state.plugin_sdk_ui_release();assert.equal(state.setting_theme,baseTheme);assert.equal(state.sdk_ui_palette.length,0);
console.log("UI palette activation, invalid input, base switch and reset passed (mocked engine)");

// SDK 4 snapshots must use the same public names as the native runtime.
const runtimeContract=JSON.parse(fs.readFileSync(path.join(root,"docs/sdk/runtime.json"),"utf8"));
for(const r of contract.channels){
    const prefix="selected."+r.target+"."+(r.effect?r.effect+".":"");
    assert.ok(runtimeContract.context.includes(prefix+r.name));
    assert.ok(source.includes('plugin_sdk_runtime_channel(tl,"'+r.target+'","'+(r.effect||"")+'","'+r.name+'"'),"Missing exact runtime snapshot channel "+r.name);
}
for(const r of contract.render)assert.ok(source.includes('motionforge_plugin_context_set("render.'+r.name+'"'));
for(const type of ["physics","audio"])for(const r of contract[type])assert.ok(source.includes('motionforge_plugin_context_set("selected.'+type+'.'+r.name+'"'));
console.log(runtimeContract.context.length+" runtime public context keys and native snapshot links verified");
