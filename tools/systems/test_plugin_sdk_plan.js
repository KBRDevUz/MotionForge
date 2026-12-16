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
const types={CAMERA:1,CAMERA_EFFECT:2,MODEL:3};
const effects=Object.fromEntries([...new Set([...source.matchAll(/e_cam_fx\.([A-Z][A-Z0-9_]*)/g)].map(x=>x[1]))].map(x=>[x,x]));
let plan=null;const state={e_value:val,e_value_type:flags,e_tl_type:types,e_cam_fx:effects,app:{tl_edit_amount:1,project_tempo:24},instance_exists:x=>!!x,physics_timeline_eligible:x=>!!x.eligible,ds_list_size:x=>x.length,ds_list_valid:Array.isArray,is_real:x=>typeof x==="number"&&Number.isFinite(x),array_length:x=>x.length,array_contains:(x,k)=>x.includes(k),array_add:(x,k)=>x.push(k),array_copy_1d:x=>x.slice(),max:Math.max,min:Math.min,round:Math.round,floor:Math.floor,clamp:(x,a,b)=>Math.max(a,Math.min(b,x)),tl_value_clamp:(k,x)=>x,tl_value_get_save_id:(k,x)=>x,action_plugin_sdk_clip:(tl,pos,rows,before)=>{plan={pos,rows,before}},action_plugin_sdk_physics:(tl,settings)=>{plan={settings}}};
vm.createContext(state);
vm.runInContext(["plugin_sdk_channel","plugin_sdk_effect","plugin_sdk_context","plugin_sdk_has_keys","plugin_sdk_apply"].map(n=>fn(n)).join("\n")+fn("physics_setting_clamp",clampSource),state);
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
console.log(n+" production GML clip/physics preflight scenarios passed (mocked engine)");

// Cross-check every public channel against the production native dispatcher and C++ rule table.
const contract=JSON.parse(fs.readFileSync(path.join(root,"docs/sdk/channels.json"),"utf8"));
const header=fs.readFileSync(path.join(root,"CppProject/Plugins/PluginContract.hpp"),"utf8");
for(const r of contract.channels){
    const tr=track(r.target==="camera"?types.CAMERA:r.target==="camera-effect"?types.CAMERA_EFFECT:types.MODEL);
    if(r.effect) tr.camera_effect_type=effects[r.effect.toUpperCase().replaceAll("-","_")];
    const found=state.plugin_sdk_channel(tr,r.target,r.effect||"",r.name);
    assert.ok(found, r.target+":"+r.effect+":"+r.name);
    assert.equal(found[0],val[r.native]);
    assert.equal(found[1],r.mode==="offset"?1:r.mode==="multiply"?2:0);
    const expected=JSON.stringify([r.target,r.effect||"",r.name,r.minimum,r.maximum,r.mode==="color",r.integral]).slice(1,-1);
    assert.ok(header.includes("{"+expected+"}"),"C++ rule drift: "+r.name);
}
console.log(contract.channels.length+" public channel mappings match native GML and C++ contract");
