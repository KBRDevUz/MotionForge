'use strict';
const need=(ok,why)=>{if(!ok)throw Error(why)};
const obj=o=>o&&typeof o==='object'&&!Array.isArray(o);
const exact=(o,k)=>need(obj(o)&&Object.keys(o).length===k.length&&k.every(x=>Object.hasOwn(o,x)),'Invalid platform fields');
const id=s=>typeof s==='string'&&s.length<=64&&/^[a-z][a-z0-9-]{0,30}(?:\.[a-z][a-z0-9-]{0,30})+$/.test(s)&&!/[\r\n]/.test(s);
function version(s){need(typeof s==='string'&&/^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})$/.test(s)&&!/[\r\n]/.test(s),'Invalid numeric version');return s.split('.').map(Number)}
function compare(a,b){for(let i=0;i<3;i++)if(a[i]!==b[i])return a[i]-b[i];return 0}
function range(o){exact(o,['min','max']);need(compare(version(o.min),version(o.max))<0,'Empty version range')}
const permissions=targets=>[...new Set(['editor.read',...targets.flatMap(t=>t==='tool'?[]:t==='ui'?['ui.modify']:t==='render-output'?['render.output']:['render','environment'].includes(t)?['project.modify']:['scene.modify'])])].sort();
const services={'render.output':'render-output','particle.emitter':'particle'};
function validate(m){
 const p=m.platform;exact(p,['type','compatibility','dependencies','conflicts','load_after','permissions','providers','update_channel']);
 need(['extension','system'].includes(p.type),'Only implemented extension/system types are supported');need(['stable','beta','alpha','development'].includes(p.update_channel),'Invalid channel');
 const c=p.compatibility;exact(c,['application','api_min','api_max','allow_prerelease']);range(c.application);need(c.api_min===6&&Number.isInteger(c.api_max)&&c.api_max>=6&&c.api_max<=999&&typeof c.allow_prerelease==='boolean','Unsupported API range');
 const list=(a,n)=>need(Array.isArray(a)&&a.length<=n,'Invalid platform list');
 list(p.dependencies,32);const deps=new Set();for(const d of p.dependencies){exact(d,['id','range','optional']);need(id(d.id)&&d.id!==m.id&&!deps.has(d.id)&&typeof d.optional==='boolean','Invalid dependency');deps.add(d.id);range(d.range)}
 for(const key of ['conflicts','load_after']){const a=p[key];list(a,32);need(new Set(a).size===a.length&&a.every(x=>id(x)&&x!==m.id),'Invalid ID list')};need(p.conflicts.every(x=>!deps.has(x)),'Dependency is also a conflict');
 list(p.permissions,8);need(JSON.stringify([...p.permissions].sort())===JSON.stringify(permissions(m.capabilities)),'Permissions must exactly match actions');
 list(p.providers,8);const ids=new Set();for(const r of p.providers){exact(r,['id','service','action','priority']);need(typeof r.id==='string'&&/^[a-z][a-z0-9-]{1,47}$/.test(r.id)&&!ids.has(r.id)&&Number.isInteger(r.priority)&&r.priority>=-100&&r.priority<=100&&Object.hasOwn(services,r.service)&&m.actions.some(a=>a.id===r.action&&a.target===services[r.service]),'Invalid provider registration');ids.add(r.id)}
 need((p.type==='system')===(p.providers.length>0),'System plugin needs a provider; extensions must not declare providers');
 need(!m.capabilities.includes('render-output')||p.providers.some(r=>r.service==='render.output'),'Render output needs a registered provider');
 return p;
}
function defaults(targets,providers=[],channel='stable'){return {type:providers.length?'system':'extension',compatibility:{application:{min:'0.1.0',max:'2.0.0'},api_min:6,api_max:6,allow_prerelease:true},dependencies:[],conflicts:[],load_after:[],permissions:permissions(targets),providers,update_channel:channel}}
module.exports={id,version,validate,defaults,permissions,services};
