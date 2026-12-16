/* Syntax and host-capability preflight; never eval/execute untrusted source.
   Native C++ VM separately checks execution limits and validates all generated data. */
(function(root,factory){const api=factory();if(typeof module==="object"&&module.exports)module.exports=api;else root.MotionForgeRuntime=api;})(globalThis,function(){
"use strict";
const check=(v,m)=>{if(!v)throw Error(m);};
const key=s=>typeof s==="string"&&/^[A-Za-z_][A-Za-z0-9_.-]{0,95}$/.test(s);
const id=s=>typeof s==="string"&&/^[A-Za-z_][A-Za-z0-9_]{0,95}$/.test(s);
const obj=x=>x&&typeof x==="object"&&!Array.isArray(x);
const exact=(o,keys)=>check(obj(o)&&Object.keys(o).every(k=>keys.includes(k)),"Unknown runtime field or object");
const str=(x,n)=>typeof x==="string"&&x.length>0&&x.length<=n&&!x.includes("\0");
const list=(x,a,b)=>Array.isArray(x)&&x.length>=a&&x.length<=b;
const numeric=s=>{check(/^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?$/.test(s)&&Number.isFinite(Number(s))&&Math.abs(Number(s))<=1e12,"Invalid runtime numeric literal");return Number(s);};
const unary=new Set(["neg","abs","sin","cos","sqrt","floor","ceil","round","not"]);
const binary=new Set(["add","sub","mul","div","mod","min","max","eq","ne","lt","le","gt","ge","and","or"]);
function metadata(){return {reads:new Set(),writes:new Set(),widths:new Set(),reports:0,instructions:0};}
function tick(m,count=1){m.instructions+=count;check(m.instructions<4096,"Runtime instruction limit");}
function mfs(source){
 const m=metadata(),labels=new Set(),jumps=[];
 for(const line of source.split(/\r?\n/)){
  const row=line.split("#")[0].trim();if(!row)continue;
  const [op,arg,...extra]=row.split(/\s+/);check(!extra.length,"Too many MFS operands");
  if(op==="label"){check(key(arg)&&!labels.has(arg)&&labels.size<4096,"Invalid/duplicate MFS label");labels.add(arg);continue;}
  tick(m);
  if(op==="push"){numeric(arg);}
  else if(["read","present","load","store","set","jump","jz"].includes(op)){
   check(key(arg),"Invalid MFS identifier");
   if(op==="read"||op==="present")m.reads.add(arg);
   if(op==="set")m.writes.add(arg);
   if(op==="jump"||op==="jz")jumps.push(arg);
  }else if(op==="frame"){const n=numeric(arg);check(Number.isInteger(n)&&n>=2&&n<=17,"Invalid frame width");m.widths.add(n);}
  else if(["clamp","report","pop","halt"].includes(op)||unary.has(op)||binary.has(op)){
   check(arg===undefined,"Unexpected MFS operand");if(op==="report")m.reports++;
  }else throw Error("Unknown MFS instruction");
 }
 check(m.instructions>0&&jumps.every(j=>labels.has(j)),"Empty source or missing MFS label");return m;
}
function tokenize(source){
 const result=[];let i=0;
 while(i<source.length){
  if(/[ \t\r\n]/.test(source[i])){i++;continue;}
  if(source.startsWith("//",i)){while(i<source.length&&source[i]!=="\n")i++;continue;}
  const rest=source.slice(i),ident=/^[A-Za-z_][A-Za-z0-9_]*/.exec(rest),num=/^(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?/.exec(rest);
  if(ident){result.push(["id",ident[0]]);i+=ident[0].length;}
  else if(num){result.push(["num",num[0]]);i+=num[0].length;}
  else if(source[i]==='"'||source[i]==="'"){
   const quote=source[i++],start=i;while(i<source.length&&source[i]!==quote){check(!/[\\\r\n]/.test(source[i]),"Invalid literal");i++;}
   check(i<source.length,"Unterminated literal");result.push(["str",source.slice(start,i++)]);
  }else{
   const token=/^(?:===|!==|==|!=|<=|>=|&&|\|\||[+\-*/%<>=!&|(){};,])/.exec(rest);check(token,"Forbidden JS subset token");result.push(["symbol",token[0]]);i+=token[0].length;
  }
  check(result.length<=16384,"Runtime token limit");
 }
 result.push(["end",""]);return result;
}
function jsSubset(source){
 const t=tokenize(source),m=metadata(),vars=new Set();let p=0,depth=0;
 const nested=f=>{check(++depth<=64,"Runtime syntax nesting limit");try{return f();}finally{depth--;}};
 const peek=()=>t[p],take=s=>peek()[0]!=="str"&&peek()[1]===s?(p++,true):false;
 const need=s=>check(take(s),"Unexpected JS subset token");
 const next=()=>{check(peek()[0]!=="end","Unexpected end of source");return t[p++];};
 const ident=()=>{const [type,v]=next();check(type==="id"&&id(v),"Expected identifier");return v;};
 const literal=()=>{const [type,v]=next();check(type==="str"&&key(v),"Expected literal host key");return v;};
 const precedence={"||":1,"&&":2,"==":3,"!=":3,"===":3,"!==":3,"<":4,">":4,"<=":4,">=":4,"+":5,"-":5,"*":6,"/":6,"%":6};
 function expr(min=1){return nested(()=>{
  if(take("-")||take("!")){expr(7);tick(m);}
  else if(take("(")){expr();need(")");}
  else{
   const [type,v]=next();
   if(type==="num"){numeric(v);tick(m);}
   else if(type==="id"){
    if(v==="true"||v==="false")tick(m);
    else if(take("(")){
     if(v==="read"||v==="present"){m.reads.add(literal());need(")");tick(m);}
     else if(v==="clamp"){expr();need(",");expr();need(",");expr();need(")");tick(m);}
     else if(unary.has(v)){expr();need(")");tick(m);}
     else if(v==="min"||v==="max"){expr();need(",");expr();need(")");tick(m);}
     else throw Error("Unknown JS subset intrinsic");
    }else{check(vars.has(v),"Unknown JS subset variable");tick(m);}
   }else throw Error("Expected numeric expression");
  }
  while(peek()[0]==="symbol"&&(precedence[peek()[1]]||0)>=min){
   const prec=precedence[next()[1]];expr(prec+1);tick(m);
  }
 });}
 function block(){nested(()=>{need("{");while(!take("}")){check(peek()[0]!=="end","Unclosed block");statement();}});}
 function statement(){nested(()=>{
  if(take("let")){const v=ident();check(!vars.has(v)&&vars.size<64,"Duplicate or excess variable");vars.add(v);need("=");expr();need(";");tick(m);}
  else if(take("if")){need("(");expr();need(")");tick(m);block();if(take("else")){tick(m);block();}}
  else if(take("while")){need("(");expr();need(")");tick(m,2);block();}
  else if(take("return")){need(";");tick(m);}
  else{
   const v=ident();
   if(v==="set"){need("(");m.writes.add(literal());need(",");expr();need(")");need(";");tick(m);}
   else if(v==="frame"){need("(");let width=1;expr();while(take(",")){check(++width<=17,"Invalid frame width");expr();}need(")");need(";");check(width>=2,"Invalid frame width");m.widths.add(width);tick(m);}
   else if(v==="report"){need("(");expr();need(")");need(";");m.reports++;tick(m);}
   else {check(vars.has(v),"Unknown JS subset statement");need("=");expr();need(";");tick(m);}
  }
 });}
 while(peek()[0]!=="end")statement();check(m.instructions>0,"Empty runtime source");return m;
}
function analyze(language,source){
 check(str(source,32768)&&new TextEncoder().encode(source).length<=32768,"Runtime source size limit");
 if(language==="mfs-1")return mfs(source);
 if(language==="js-subset-1")return jsSubset(source);
 throw Error("Unsupported source language");
}
function validateRuntime(runtime,contract,ids,used){
 exact(runtime,["modules","actions"]);check(list(runtime.modules,1,8)&&list(runtime.actions,1,32),"Invalid runtime module/action count");
 const inputs=new Set(["project.tempo","project.frame","project.width","project.height","selection.count"]);
 for(const row of contract.render)inputs.add("render."+row.name);
 for(const type of ["audio","physics"])for(const row of contract[type])inputs.add("selected."+type+"."+row.name);
 for(const row of contract.channels)inputs.add("selected."+row.target+"."+(row.effect?row.effect+".":"")+row.name);
 const modules=new Map(),usedModules=new Set();
 for(const item of runtime.modules){
  exact(item,["name","language","source"]);
  check(str(item.name,64)&&/^[a-z][a-z0-9_-]{0,47}\.(js|mfs)$/.test(item.name)&&!modules.has(item.name),"Invalid or duplicate runtime module name");
  check((item.language==="mfs-1"&&item.name.endsWith(".mfs"))||(item.language==="js-subset-1"&&item.name.endsWith(".js")),"Module extension and language mismatch");
  const result=analyze(item.language,item.source);check([...result.reads].every(v=>inputs.has(v)),"Unknown runtime input key");
  modules.set(item.name,result);
 }
 const clipTypes=["camera","timeline","camera-effect","material","light","environment"];
 const fields={
  render:contract.render.map(r=>r.name),audio:contract.audio.map(r=>r.name),physics:contract.physics.map(r=>r.name),
  ui:contract.ui.colors,particle:["color","rate","lifetime","speed","spread","size","opacity","radius"],
  "render-output":["r.r","r.g","r.b","r.bias","g.r","g.g","g.b","g.bias","b.r","b.g","b.b","b.bias","gamma"],tool:[]
 };
 for(const a of runtime.actions){
  check(obj(a)&&str(a.id,48)&&/^[a-z][a-z0-9-]{1,47}$/.test(a.id)&&!ids.has(a.id)&&str(a.name,80)&&str(a.description,512)&&modules.has(a.module)&&contract.capabilities.includes(a.target),"Invalid runtime identity, target or module");
  ids.add(a.id);used.add(a.target);usedModules.add(a.module);
  const m=modules.get(a.module),common=["id","name","description","target","module"];
  if(clipTypes.includes(a.target)){
   exact(a,[...common,"effect","channels","transition"]);
   check(a.target==="camera-effect"?str(a.effect,32):!Object.hasOwn(a,"effect"),"Unexpected effect selector");
   check(contract.transitions.includes(a.transition)&&list(a.channels,1,16)&&new Set(a.channels).size===a.channels.length,"Invalid runtime clip metadata");
   for(const key of a.channels)check(contract.channels.some(r=>r.target===a.target&&(r.effect||"")===(a.effect||"")&&r.name===key),"Unsupported runtime clip channel");
   check(!m.writes.size&&m.widths.size>0&&[...m.widths].every(w=>w===a.channels.length+1),"Runtime frame width mismatch");
  }else{
   if(a.target==="ui"){
    exact(a,[...common,"ui"]);exact(a.ui,["base","density","shortcuts"]);
    check(contract.ui.bases.includes(a.ui.base)&&contract.ui.densities.includes(a.ui.density),"Invalid runtime UI metadata");
    const rows=a.ui.shortcuts??[],actions=new Set();check(list(rows,0,6),"Invalid UI shortcuts");
    for(const row of rows){exact(row,["label","action"]);check(str(row.label,40)&&contract.ui.shortcut_actions.includes(row.action)&&!actions.has(row.action),"Invalid runtime UI shortcut");actions.add(row.action);}
   }else if(a.target==="particle"){exact(a,[...common,"particle_mode"]);check(["plume","falling","rising","circle","random"].includes(a.particle_mode),"Invalid particle mode");}
   else exact(a,common);
   check(!m.widths.size&&[...m.writes].every(v=>(fields[a.target]||[]).includes(v)),"Runtime output field not allowed");
   check(a.target==="tool"?m.reports>0&&!m.writes.size:m.writes.size>0,"Runtime action has no output");
  }
 }
 check(usedModules.size===modules.size,"Unused runtime module");return runtime.actions.length;
}
return {analyze,validateRuntime};
});
