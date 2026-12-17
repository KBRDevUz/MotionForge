"use strict";
// Source-level regression checks; no Windows executable or GPU is exercised.
const fs=require("node:fs"),path=require("node:path"),vm=require("node:vm"),assert=require("node:assert/strict");
const root=path.resolve(__dirname,"../..");
const read=n=>fs.readFileSync(path.join(root,"GmProject/scripts",n,n+".gml"),"utf8");
const readFile=n=>fs.readFileSync(path.join(root,n),"utf8");
function fn(name,source){
 const start=source.indexOf("function "+name+"("); assert(start>=0,name);
 let end=source.indexOf("{",start)+1,depth=1;
 while(depth&&end<source.length){if(source[end]==="{")depth++;if(source[end]==="}")depth--;end++;}
 assert.equal(depth,0,name);
 return source.slice(start,end);
}
const context=vm.createContext({max:Math.max,min:Math.min,ceil:Math.ceil,floor:Math.floor,
 clamp:(x,a,b)=>Math.min(b,Math.max(a,x)),string:String,string_format:(n,_a,b)=>Number(n).toFixed(b)});
for(const [name,source] of [["timeline_overview_bounds","tab_timeline"],["inspector_transform_layout","tab_frame_editor_buttons"],
 ["export_estimated_seconds","window_draw_export"],["export_size","window_draw_export"]]){
 vm.runInContext(fn(name,read(source)),context);
}
let overviews=0;
for(const extent of [0,1,15,180,3600,108000])for(const width of [60,90,200,720,1920])for(const zoom of [.25,.5,1,8,32])for(const scroll of [-100,0,40,10000000]){
 const [view,span,left]=context.timeline_overview_bounds(extent,width,zoom,scroll);
 assert(view>0 && span>=view+1 && left>=0 && left+view<=span+1e-9);
 overviews++;
}
let layouts=0;
for(let width=24;width<=1000;width+=4)for(const count of [3,4]){
 const [columns,narrow,rows]=context.inspector_transform_layout(width,count);
 assert(columns>=1&&rows>=1&&columns*rows>=count);
 if(!narrow)assert(width>=count*28+92);
 for(let slot=0;slot<count;slot++) {
  const x=width-24-(slot%columns)*28;
  assert(x>=0&&x+24<=width&&Math.floor(slot/columns)<rows);
 }
 layouts++;
}
assert.equal(context.export_estimated_seconds(100,0,1),-1);
assert.equal(context.export_estimated_seconds(100,12,0),-1);
assert.equal(context.export_estimated_seconds(100,25,5),15);
assert.equal(context.export_estimated_seconds(100,100,5),0);
assert.equal(context.export_estimated_seconds(100,101,5),0);
assert.equal(context.export_size(0),"0 B");
assert.equal(context.export_size(1024),"1.00 KiB");
assert.equal(context.export_size(1048576),"1.00 MiB");
assert.equal(context.export_size(5368709120),"5.00 GiB");
const studio=fn("action_material_studio",read("tab_frame_editor_material"));
assert.match(studio,/if \(data = ""\) return 0/);
assert.match(studio,/file_copy_lib\(paths\[i\], destination\)/);
assert.match(studio,/action_res_image_load\(destination, e_res_type.TEXTURE\)/);
assert.match(studio,/action_res_material_format/);
assert.match(studio,/tl_value_set\(e_value.ALPHA/);
assert.match(studio,/tl_value_set\(ids\[i\], imported\[i\]/);
assert(studio.indexOf("action_res_image_load")<studio.indexOf("tl_value_set_start"));
const native=readFile("CppProject/UI/MaterialStudio.hpp");
for(const contract of ["motionforge.material","*.mfmatreial","QSaveFile","validateMaterialPng","MaxTextureBytes","MaxMaterialBytes","MaxTextureSide","QImageReader","QMessageBox::question"])assert(native.includes(contract),contract);
const render=read("window_draw_export"),update=read("export_update");
assert.match(render,/file_get_size\(export_filename\)/);
assert.match(update,/export_bytes_written \+= max\(0, file_get_size\(output\)\)/);
assert.match(update,/export_done_movie\(false\)/);
assert.match(fn("export_confirm_stop",update),/export_done_image\(false\)/);
assert.doesNotMatch(fn("export_confirm_stop",update),/surface_save_lib/);
assert.match(read("export_start"),/export_progress_start = get_timer\(\)/);
assert.match(read("render_world_start_light"),/max\(render_light_near \+ .01, tl.value\[e_value.LIGHT_RANGE\]\)/);
assert.match(read("render_high_shadows_shadowless"),/max\(1.01, light.value\[e_value.LIGHT_RANGE\]\)/);
assert.match(read("tl_value_clamp"),/case e_value.ENV_GODRAY_STRENGTH:\s*case e_value.LIGHT_STRENGTH:/);
for(const key of ["LIGHT_STRENGTH","LIGHT_SIZE","LIGHT_SPECULAR_STRENGTH","LIGHT_SPOT_RADIUS","LIGHT_SPOT_SHARPNESS"])assert(read("tab_frame_editor_light").includes("e_value."+key));
console.log(overviews+" overview ranges, "+layouts+" transform layouts, ETA/byte cases and material/render/lighting integration checks passed.");
