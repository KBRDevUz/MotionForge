"use strict";
const fs=require("fs"),path=require("path"),assert=require("node:assert/strict"),vm=require("node:vm");
const read=p=>fs.readFileSync(path.resolve(__dirname,"../..",p),"utf8");
const gml=read("GmProject/scripts/plugin_sdk/plugin_sdk.gml");
const extract=name=>gml.match(new RegExp("function "+name+"\\([\\s\\S]*?\\n}"))[0]
    .replaceAll("[?","[").replaceAll("[|","[");
const tracks={A:{selected:true,value:[1]},B:{selected:true,value:[2]}};
let record,transactions=0;
const ctx=vm.createContext({
    history_undo:false,history_redo:false,ds_list_valid:Array.isArray,ds_list_size:a=>a.length,
    ds_map_valid:o=>!!o,is_real:Number.isFinite,is_string:v=>typeof v==="string",
    array_add:(a,v)=>a.push(v),array_length:a=>a.length,array_contains:(a,v)=>a.includes(v),
    array_copy_1d:a=>a.slice(),save_id_find:id=>tracks[id],save_id_get:t=>t===tracks.A?"A":"B",
    instance_exists:Boolean,string:String,round:Math.round,abs:Math.abs,e_value:{amount:1,TRANSITION:1},
    tl_value_get_save_id:(i,v)=>v,tl_value_clamp:(i,v)=>v,ai_scene_channel:(t,p)=>p==="material/opacity"?[0]:null,
    plugin_sdk_has_keys:t=>!!t.busy,plugin_sdk_write_keys:(t,positions,rows)=>{t.keys=positions;t.rows=rows;},
    plugin_sdk_restore_keys:t=>{delete t.keys;},plugin_sdk_refresh:()=>{},
    history_set:()=>{transactions++;return record={};}
});
for(const name of ["ai_scene_bounded","action_ai_batch","ai_scene_apply"]) vm.runInContext(extract(name),ctx);
const edit=(target,value=.5)=>({target,frame:2,value,property:"material/opacity"});
const apply=edits=>ctx.ai_scene_apply({edits},["A","B"]);
for(const invalid of [edit("C"),edit("B",2),edit("B",NaN),edit("A"),{...edit("B"),frame:1.5},{...edit("B"),property:"unknown"}])
    assert.notEqual(apply([edit("A"),invalid]),"");
tracks.B.busy=true;assert.notEqual(apply([edit("A"),edit("B")]),"");tracks.B.busy=false;
assert.equal(transactions,0);assert(!tracks.A.keys);
assert.equal(apply([edit("A"),edit("B")]),"");assert.equal(transactions,1);
ctx.history_data=record;ctx.history_undo=true;ctx.action_ai_batch();assert(!tracks.A.keys && !tracks.B.keys);
ctx.history_undo=false;ctx.history_redo=true;ctx.action_ai_batch();assert(tracks.A.keys && tracks.B.keys);
assert.equal(transactions,1);
const ui=read("CppProject/UI/AIAssistant.hpp");
assert(ui.includes("QDockWidget") && !ui.includes("ChatDialog"));
assert(!read(".github/workflows/motionforge-windows-build.yml").match(/^  publish:/m));
console.log("Lumi GML validation and grouped replay passed with mocked editor primitives");
