/* MotionForge SDK 1/2/3/4/5 settings semantic validator. Runs locally in the browser or Node.js. */
(function (root, factory) {
  const api = factory(typeof module === "object" && module.exports ? require("./sdk-runtime-validator.js") : root.MotionForgeRuntime);
  if (typeof module === "object" && module.exports) module.exports = api;
  else root.MotionForgeSDK = api;
})(typeof globalThis !== "undefined" ? globalThis : this, function (runtimeValidator) {
  "use strict";
  const id = /^[a-z][a-z0-9-]{1,30}\.[a-z][a-z0-9-]{1,30}$/;
  const version = /^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})$/;
  const full = (re,value) => typeof value === "string" && re.exec(value)?.[0] === value;
  const caps = ["camera","timeline","camera-effect","material","light","physics","particle","environment","render","audio","ui","tool","render-output"];
  const rgb = /^#[0-9a-fA-F]{6}$/;
  const check = (ok, why) => { if (!ok) throw Error(why); };
  const obj = x => x !== null && typeof x === "object" && !Array.isArray(x);
  const str = (x,max) => typeof x === "string" && x.length > 0 && x.length <= max && !x.includes("\0");
  const num = (x,min,max,integer=false) => typeof x === "number" && Number.isFinite(x) && x >= min && x <= max && (!integer || Number.isInteger(x));
  const exact = (o,keys) => check(obj(o) && Object.keys(o).every(k => keys.includes(k)), "Unknown field or invalid object");
  const list = (x,min,max) => Array.isArray(x) && x.length >= min && x.length <= max;
  const setEqual = (a,b) => a.size === b.size && [...a].every(x => b.has(x));
  function validate(raw, contract) {
    check(typeof raw === "string" && new TextEncoder().encode(raw).length <= 262144, "Package exceeds 256 KiB");
    const p = JSON.parse(raw);
    check(obj(p) && typeof p.id === "string" && full(id,p.id) && typeof p.version === "string" && full(version,p.version), "Invalid package ID or version");
    check((p.api_version===1 && p.schema===1 && p.kind==="particle-presets") || ([2,3,4,5].includes(p.api_version) && p.schema===p.api_version && p.kind==="editor-extensions"),"Unsupported API/schema/kind");
    const v2 = p.api_version>=2;
    const allowed=caps.slice(0,p.api_version===4?13:p.api_version>=3?11:7);
    if (v2) exact(p,["schema","id","version","api_version","kind","capabilities","presets","commands",...(p.api_version===4?["runtime"]:[])]);
    const presets = p.presets === undefined && v2 ? [] : p.presets;
    const commands = v2 && p.commands!==undefined ? p.commands : [];
    check(list(presets,v2?0:1,32) && list(commands,0,32) && presets.length+commands.length<=32,"Invalid contribution count");
    const used = new Set(), names = new Set(), ids = new Set();
    for (const entry of presets) {
      if(v2) exact(entry,["name","mode","color","rate","lifetime","speed","spread","size","opacity","radius"]);
      check(obj(entry) && str(entry.name,80) && !names.has(entry.name), "Invalid or duplicate particle preset name");
      names.add(entry.name); used.add("particle");
      check(["plume","falling","rising","circle","random"].includes(entry.mode) && typeof entry.color==="string" && full(rgb,entry.color), "Invalid particle mode/color");
      for(const [key,lo,hi] of [["rate",1,300],["lifetime",.1,30],["speed",0,512],["spread",0,512],["size",.1,16],["opacity",0,1],["radius",0,512]]) check(num(entry[key],lo,hi),"Invalid particle "+key);
    }
    for (const c of commands) {
      check(obj(c) && typeof c.id==="string" && full(/^[a-z][a-z0-9-]{1,47}$/,c.id) && !ids.has(c.id) && str(c.name,80) && str(c.description,512), "Invalid or duplicate command identity");
      ids.add(c.id); used.add(c.target);
      check(allowed.includes(c.target) && !["particle","tool","render-output"].includes(c.target),"Unsupported command capability");
      if(["render","audio","ui"].includes(c.target)) {
        exact(c,["id","name","description","target","settings"]);
        check(obj(c.settings),"Invalid profile settings");
        if(c.target==="ui") {
          const p=c.settings;
          exact(p,["base","density","colors","shortcuts"]);
          check(contract.ui.bases.includes(p.base) && contract.ui.densities.includes(p.density),"Invalid UI base or density");
          exact(p.colors,contract.ui.colors);
          for(const key of contract.ui.colors) check(full(rgb,p.colors[key]),"Invalid UI color "+key);
          const lum=color=>{const v=[1,3,5].map(i=>parseInt(color.slice(i,i+2),16)/255).map(x=>x<=.04045?x/12.92:Math.pow((x+.055)/1.055,2.4));return .2126*v[0]+.7152*v[1]+.0722*v[2];};
          const contrast=(a,b)=>{const x=lum(p.colors[a]),y=lum(p.colors[b]);return (Math.max(x,y)+.05)/(Math.min(x,y)+.05);};
          for(const role of ["surface.top","surface.middle","surface.bottom","input","toolbar"]) check(contrast("text",role)>=4.5 && contrast("secondary",role)>=4.5,"UI text contrast too low");
          check(contrast("accent","button.text")>=4.5 && contrast("accent","surface.middle")>=3,"UI accent/button contrast too low");
          const shortcuts=p.shortcuts===undefined?[]:p.shortcuts;
          check(list(shortcuts,0,6),"Invalid UI shortcuts");
          const actions=new Set();
          for(const row of shortcuts){
            exact(row,["label","action"]);
            check(str(row.label,40) && contract.ui.shortcut_actions.includes(row.action) && !actions.has(row.action),"Unsupported or duplicate UI action");
            actions.add(row.action);
          }
        } else {
          const keys=Object.keys(c.settings), rules=contract[c.target];
          check(keys.length>=1 && keys.length<=rules.length,"Invalid profile field count");
          for(const key of keys){
            const r=rules.find(x=>x.name===key);
            check(r && (r.mode==="color"?full(rgb,c.settings[key]):num(c.settings[key],r.minimum,r.maximum,r.integral)),"Invalid profile field "+key);
          }
        }
        continue;
      }
      if(c.target==="physics") {
        exact(c,["id","name","description","target","settings"]);
        check(obj(c.settings) && Object.keys(c.settings).length===11,"Complete 11-field physics profile required");
        for(const r of contract.physics) check(num(c.settings[r.name],r.minimum,r.maximum,r.integral),"Invalid physics "+r.name);
        continue;
      }
      exact(c,["id","name","description","target","effect","channels","frames","transition"]);
      check(c.target==="camera-effect" ? str(c.effect,32) : !Object.hasOwn(c,"effect"), "Invalid effect selector");
      check(contract.transitions.includes(c.transition),"Unknown transition");
      check(list(c.channels,1,16) && new Set(c.channels).size===c.channels.length && list(c.frames,1,128),"Invalid clip channels or frame count");
      const rules = c.channels.map(name => {
        const r=contract.channels.find(r=>r.name===name && r.target===c.target && (r.effect||"")===(c.effect||""));
        check(r, "Unsupported channel: "+String(name));return r;
      });
      let previous=-1;
      for(const row of c.frames) {
        check(list(row,rules.length+1,rules.length+1) && num(row[0],0,3600,true) && row[0]>previous && (previous>=0 || row[0]===0),"Invalid frame row, order or offset");
        previous=row[0];
        rules.forEach((r,i)=>check(r.mode==="color" ? typeof row[i+1]==="string" && full(rgb,row[i+1]) : num(row[i+1],r.minimum,r.maximum,r.integral),"Invalid value for "+r.name));
      }
    }
    const runtimeCount=p.api_version===4&&Object.hasOwn(p,"runtime")?runtimeValidator.validateRuntime(p.runtime,contract,ids,used):0;
    check(presets.length+commands.length+runtimeCount>=1&&presets.length+commands.length+runtimeCount<=32,"Invalid total contribution count");
    if(v2) {
      check(list(p.capabilities,1,allowed.length) && p.capabilities.every(x=>allowed.includes(x)) && new Set(p.capabilities).size===p.capabilities.length && setEqual(used,new Set(p.capabilities)),"Capabilities must exactly match contributions");
    }
    return {id:p.id,version:p.version,api_version:p.api_version,capabilities:[...used].sort(),commands:commands.length,presets:presets.length,runtime_actions:runtimeCount};
  }
  return {validate};
});
