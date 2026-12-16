'use strict';
// Mirrors PluginWorkspace.hpp. Layout is a signed, optional SDK 6 resource.
function validate(layout,manifest){
 const need=(test,message)=>{if(!test)throw Error('Workspace: '+message)};
 const exact=(o,keys)=>need(o&&typeof o==='object'&&!Array.isArray(o)&&Object.keys(o).every(k=>keys.includes(k)),'Unknown field or invalid object');
 const str=(s,n)=>typeof s==='string'&&s.length>0&&s.length<=n&&!s.includes('\0');
 const caption=(s,n)=>str(s,n)&&s.trim().length>0&&!/[\r\n]/.test(s);
 const id=s=>typeof s==='string'&&/^[a-z][a-z0-9-]{0,47}$/.test(s);
 const num=n=>typeof n==='number'&&Number.isFinite(n)&&Math.abs(n)<=1000000&&Math.abs(n*1000-Math.round(n*1000))<1e-6;
 exact(layout,['schema','buttons']);
 need(manifest.api_version===6&&layout.schema===1&&Array.isArray(layout.buttons)&&layout.buttons.length>=1&&layout.buttons.length<=12,'SDK 6, layout schema 1 and 1–12 buttons required');
 const ids=new Set();let count=0;
 for(const b of layout.buttons){
  exact(b,['id','label','placement','action','modal']);
  need(id(b.id)&&!ids.has(b.id)&&caption(b.label,40)&&id(b.action)&&['toolbar','workspace'].includes(b.placement),'Invalid button');
  ids.add(b.id);if(b.placement==='toolbar')need(++count<=3,'At most three toolbar buttons per package');
  const action=manifest.actions.find(a=>a.id===b.action);need(action&&!['particle','render-output'].includes(action.target),'Unsupported or unbound action');
  if(!Object.hasOwn(b,'modal'))continue;
  const m=b.modal;exact(m,['title','description','columns','size','submit','controls']);
  need(caption(m.title,80)&&str(m.description,512)&&caption(m.submit,32)&&[1,2].includes(m.columns)&&['compact','wide'].includes(m.size)&&Array.isArray(m.controls)&&m.controls.length<=16,'Invalid modal');
  const fields=new Set();
  for(const f of m.controls){
   need(f&&typeof f==='object'&&!Array.isArray(f),'Invalid control');
   if(['heading','text'].includes(f.type)){exact(f,['type','label']);need(str(f.label,f.type==='heading'?80:512),'Invalid content');continue}
   if(f.type==='separator'){exact(f,['type']);continue}
   need(id(f.id)&&!fields.has(f.id)&&caption(f.label,80),'Invalid or duplicate field');fields.add(f.id);
   if(f.type==='number'){exact(f,['type','id','label','min','max','default','step']);need([f.min,f.max,f.default,f.step].every(num)&&f.min<f.max&&f.default>=f.min&&f.default<=f.max&&f.step>0&&f.step<=f.max-f.min,'Invalid number range')}
   else if(f.type==='switch'){exact(f,['type','id','label','default']);need(typeof f.default==='boolean','Invalid switch default')}
   else if(f.type==='select'){exact(f,['type','id','label','default','options']);need(Array.isArray(f.options)&&f.options.length>=1&&f.options.length<=12&&f.options.every(s=>caption(s,80))&&new Set(f.options).size===f.options.length&&Number.isInteger(f.default)&&f.default>=0&&f.default<f.options.length,'Invalid select')}
   else need(false,'Unknown control type');
  }
 }
 return layout;
}
module.exports={validate};
