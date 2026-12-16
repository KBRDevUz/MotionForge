/* Compile the native VM probe and execute the exact documented SDK 4 source modules.
   This does not compile Qt/GML or exercise the real GPU. Run with Node and C++17. */
"use strict";
const fs=require("node:fs"),path=require("node:path"),os=require("node:os"),assert=require("node:assert/strict"),{execFileSync}=require("node:child_process");
const root=path.resolve(__dirname,"../.."),tmp=fs.mkdtempSync(path.join(os.tmpdir(),"mf-sdk4-"));
const channel=require(path.join(root,"docs/sdk/channels.json")),runtime=require(path.join(root,"docs/sdk/runtime.json"));
const version=process.platform==="win32"?".exe":"",bin=path.join(tmp,"probe"+version);
const folder=path.join(root,"docs/sdk/examples");
const bounded=(value,min,max,integer=false)=>Number.isFinite(value)&&value>=min&&value<=max&&(!integer||Number.isInteger(value));
let count=0;
try{
 execFileSync(process.env.CXX||"g++",["-std=c++17","-Wall","-Wextra","-Werror",path.join(__dirname,"plugin_runtime_example_probe.cpp"),"-o",bin],{stdio:"inherit"});
 for(const file of fs.readdirSync(folder).filter(n=>n.endsWith(".mfplugin"))){
  const p=JSON.parse(fs.readFileSync(path.join(folder,file),"utf8")),modules=new Map(p.runtime.modules.map(m=>[m.name,m]));
  for(const a of p.runtime.actions){
   const m=modules.get(a.module),source=path.join(tmp,"module"+(m.language==="mfs-1"?".mfs":".js"));
   fs.writeFileSync(source,m.source);
   const response=execFileSync(bin,[m.language,source],{encoding:"utf8"}),fields=new Map(),rows=[];let report=false;
   for(const line of response.trim().split("\n")){
    const [tag,...values]=line.trim().split(/\s+/);
    if(tag==="F")fields.set(values[0],Number(values[1]));
    else if(tag==="R")rows.push(values.map(Number));
    else if(tag==="T"){assert.ok(Number.isFinite(Number(values[0])));report=true;}
   }
   if(["camera","timeline","camera-effect","material","light","environment"].includes(a.target)){
    const rules=a.channels.map(k=>channel.channels.find(r=>r.target===a.target&&(r.effect||"")===(a.effect||"")&&r.name===k));
    assert.ok(rows.length&&rows[0][0]===0);assert.equal(fields.size,0);
    let prev=-1;for(const row of rows){assert.ok(bounded(row[0],0,3600,true)&&row[0]>prev&&row.length===rules.length+1);prev=row[0];rules.forEach((r,i)=>assert.ok(bounded(row[i+1],r.minimum,r.maximum,r.integral)));}
   }else if(["render","audio","physics"].includes(a.target)){
    assert.ok(fields.size);for(const [k,v] of fields){const r=channel[a.target].find(x=>x.name===k);assert.ok(r&&bounded(v,r.minimum,r.maximum,r.integral));}
    if(a.target==="physics")assert.equal(fields.size,11);
   }else if(a.target==="tool"){assert.ok(report&&!fields.size&&!rows.length);}
   else if(a.target==="render-output"){assert.ok(fields.size);for(const [k,v] of fields){const r=runtime.render_output.fields[k];assert.ok(r&&bounded(v,r.minimum,r.maximum));}}
   else if(a.target==="ui"){assert.deepEqual([...fields.keys()].sort(),channel.ui.colors.slice().sort());for(const v of fields.values())assert.ok(bounded(v,0,16777215,true));}
   else if(a.target==="particle"){
    const rules={color:[0,16777215,true],rate:[1,300],lifetime:[.1,30],speed:[0,512],spread:[0,512],size:[.1,16],opacity:[0,1],radius:[0,512]};
    assert.equal(fields.size,Object.keys(rules).length);for(const [k,v] of fields)assert.ok(rules[k]&&bounded(v,...rules[k]));
   }else throw Error("Unrecognized target");
   count++;
  }
 }
 console.log(count+" real SDK 4 example actions executed in the native VM with representative inputs and validated output");
}finally{fs.rmSync(tmp,{recursive:true,force:true});}
