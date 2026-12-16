'use strict';
const platform=require('./platform');
const templates={
 tool:{target:'tool',name:'Inspect frame',id:'inspect-frame',description:'Reports the current frame from the editor snapshot.',body:'out.report(r.get("project.frame",0));'},
 camera:{target:'camera',name:'Camera dolly',id:'camera-dolly',description:'Creates a native 24-frame field-of-view animation.',fields:{channels:['fov'],transition:'linear'},body:'out.frame(0,{r.get("selected.camera.fov",60)});out.frame(24,{40});'},
 'render-provider':{target:'render-output',name:'Warm output',id:'warm-output',description:'A warm RGB output transform for finished images.',service:'render.output',body:'(void)r;out.field("r.r",1.08);out.field("b.b",0.9);out.field("gamma",1.05);'},
 'particle-provider':{target:'particle',name:'Embers',id:'embers',description:'Creates an editable rising particle emitter.',service:'particle.emitter',fields:{particle_mode:'rising'},body:'(void)r;out.field("color",0xffb25c);out.field("rate",50);out.field("lifetime",2);out.field("speed",25);out.field("spread",12);out.field("size",0.8);out.field("opacity",0.9);out.field("radius",1);'},
 audio:{target:'audio',name:'Audio fade level',id:'audio-level',description:'Reduces selected audio keyframe volume.',body:'out.field("volume",r.get("selected.audio.volume",1)*0.5);'}
};
function template(key,channel){const t=templates[key];if(!t)throw Error('Unknown template: '+key);const action={id:t.id,name:t.name,description:t.description,target:t.target,...(t.fields||{})};const providers=t.service?[{id:t.id,service:t.service,action:t.id,priority:20}]:[];return {action,platform:platform.defaults([t.target],providers,channel),handler:'if(r.action!=="'+t.id+'")return false;'+t.body+'return true;'}}
function source(t,dll){const body=t.handler.replace('!==','!=');return '#include "mfplugin.hpp"\n'+(dll?'extern "C" MFPLUGIN_EXPORT int32_t MFPLUGIN_CALL mfplugin_run_v1(const char* request,size_t length,char* output,size_t capacity,size_t* used){return mf::invoke(request,length,output,capacity,used,[](const mf::Request& r,mf::Reply& out){'+body+'});}\n':'int main(){try{auto r=mf::read();mf::Reply out;auto handler=[](const mf::Request& r,mf::Reply& out){'+body+'};if(!handler(r,out))return 2;out.finish();return 0;}catch(...){return 1;}}\n')}
module.exports={template,source,templates};
