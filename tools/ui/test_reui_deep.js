"use strict";
// Focused source tests of production GML geometry, using a mocked draw API.
const fs=require("node:fs"),path=require("node:path"),vm=require("node:vm"),assert=require("node:assert/strict");
const root=path.resolve(__dirname,"../..");
const read=name=>fs.readFileSync(path.join(root,"GmProject/scripts",name,name+".gml"),"utf8");
function extract(name,source){
 const start=source.indexOf("function "+name+"(");assert(start>=0,name);
 let open=source.indexOf("{",start),depth=1,end=open+1;
 while(depth&&end<source.length){if(source[end]==="{")depth++;else if(source[end]==="}")depth--;end++;}
 assert.equal(depth,0,name);
 return source.slice(start,end).replace(/\bmod\b/g,"%");
}
const header=read("tab_timeline_header"),shared=read("draw_button_label");
let points=[],boxes=[],batches=0,alpha=1;
const sandbox=vm.createContext({min:Math.min,max:Math.max,ceil:Math.ceil,floor:Math.floor,pr_trianglefan:1,
 draw_get_alpha:()=>alpha,draw_primitive_begin:()=>{batches++},draw_primitive_end:()=>{},
 draw_vertex_color:(x,y,color,a)=>points.push({x,y,color,a}),draw_box:(...args)=>boxes.push(args)});
for(const [name,source] of [["tab_timeline_header_layout",header],["tab_timeline_header_position",header],["draw_button_surface",shared],["draw_control_surface",shared]])
 vm.runInContext(extract(name,source),sandbox);
const layout=sandbox.tab_timeline_header_layout,pos=sandbox.tab_timeline_header_position;
let layouts=0;
for(const w of [64,80,96,128,160,200,240,320,375,480,640,800,1024,1280,1366,1920,2560])
 for(const h of [80,96,112,128,160,200,256,320,480,720])
 for(const listw of [0,100,196,250,400,900])
 for(const advanced of [false,true]){
   const [hh,columns,timecells,capacity,pages,nav]=layout(w,h,listw,advanced);
   assert(hh>=32&&hh%32===0&&columns>=1&&capacity>=columns&&pages>=1);
   assert.equal(capacity,columns*(hh/32));const count=advanced?29:28;
   assert(pages*capacity>=timecells+count);
   assert(hh<=Math.max(32,Math.floor((h-80)/32)*32),"toolbar consumed the track area");
   const seen=new Set();
   for(let page=0;page<pages;page++){
     const occupied=[];
     for(let slot=timecells;slot<timecells+count;slot++){
       const [x,y]=pos(slot,page*capacity,capacity,columns,0,0,w);
       if(slot<page*capacity||slot>=(page+1)*capacity){assert(x>w);continue;}
       assert(x>=4&&x+24<=w&&y>=4&&y+24<=hh,"visible control outside header");
       assert(!occupied.some(([xx,yy])=>xx===x&&yy===y),"overlapping controls");
       occupied.push([x,y]);assert(!seen.has(slot),"duplicate action");seen.add(slot);
     }
     if(pages>1)assert(4+(columns+nav-1)*28+24<=w,"page navigation outside dock");
   }
   assert.equal(seen.size,count,"an action is unreachable");layouts++;
 }
const declared=[...header.matchAll(/draw_button_icon\("([^"]+)"/g)].map(m=>m[1]);
const expected=["timeline/previouskeyframe","timeline/previousframe","timeline/stop","timeline/play","timeline/playregion","timeline/nextframe","timeline/nextkeyframe","timeline/loop","timeline/seamlessloop","timeline/zoomout","timeline/zoomin","timeline/intervals","timeline/intervalsettings","timeline/recordkeyframes","timeline/recordkeyframessettings","tab/popout","tab/popback","timeline/keyframescreate","timeline/keyframescut","timeline/keyframescopy","timeline/keyframespaste","timeline/keyframesdelete","timeline/transitionlinear","timeline/transitioneasein","timeline/transitioneaseout","timeline/transitioneaseinout","timeline/transitioninstant","timeline/editcurve","timeline/walkcycle","timeline/runcycle","timeline/header/pageprev","timeline/header/pagenext"];
assert.equal(new Set(declared).size,expected.length);for(const id of expected)assert(declared.includes(id),id);
assert.equal((header.match(/slot \+= 1/g)||[]).length,29,"slot count differs from declared advanced controls");
assert.match(read("tab_timeline"),/headerh = headerlayout\[0\]/);assert.match(read("tab_timeline"),/tab_timeline_header\(headerx, headery, headerw, headerlayout\[0\], headerlayout\)/);
assert.match(read("tab_timeline_markers"),/setting_timeline_autoscroll[^\n]*barw > 0/);
let surfaces=0;
for(const w of [0,1,2,4,12,24,100,680])for(const h of [0,1,2,4,12,24,40,480])for(const radius of [0,1,2,5,7,100])for(const a of [0,.25,1]){
 points=[];boxes=[];batches=0;alpha=.5; sandbox.draw_button_surface(10,20,w,h,123,a,radius);
 if(w<=0||h<=0||a===0){assert(!points.length&&!boxes.length&&!batches);continue;}
 if(points.length){
   assert.equal(batches,1);for(const v of points){assert(v.x>=10-1e-8&&v.x<=10+w+1e-8&&v.y>=20-1e-8&&v.y<=20+h+1e-8);assert.equal(v.a,a*.5);assert.equal(v.color,123);}
 }else assert.equal(boxes.length,1);
 surfaces++;
}
const sharedCalls=["draw_inputbox","draw_button_menu","draw_switch","draw_meter","draw_meter_range","draw_button_icon","draw_togglebutton","draw_textfield_group","draw_dragger","draw_button_color","draw_button_swatch","draw_button_accent","draw_loading_bar","draw_subheader","draw_button_collapse","draw_keybind","list_item_draw","sortlist_draw","menu_draw","menu_settings_draw","context_menu_draw_level","scrollbar_draw","popup_draw","popup_new_project_draw","popup_save_as_draw","tab_timeline_list","tab_timeline_keyframes","tab_timeline_markers","draw_recent"];
for(const name of sharedCalls)assert.match(read(name),/draw_(button|control)_surface\(/,name);
console.log(layouts+" adaptive timeline layouts; all controls reachable and non-overlapping. "+surfaces+" rounded geometry cases. "+sharedCalls.length+" shared-surface integration checks passed.");
for(const name of ["draw_action_grid_layout","draw_action_grid_position"])vm.runInContext(extract(name,shared),sandbox);
let grids=0;
for(let w=36;w<=640;w+=4)for(let n=1;n<=10;n++){
 const g=sandbox.draw_action_grid_layout(w,n),seen=new Set();
 for(let i=0;i<n;i++){const [x,y]=sandbox.draw_action_grid_position(0,0,g,i);assert(x>=0&&x+24<=w&&y>=0&&y+24<=g[1]);const key=x+":"+y;assert(!seen.has(key));seen.add(key);}
 assert.equal(seen.size,n);grids++;
}
for(const name of ["tab_renderer","tab_properties_library","tab_properties_resources"]){assert.match(read(name),/draw_action_grid_surface\(/);assert.match(read(name),/tab_control\(grid\[1\]\)/);}
for(const name of ["preview_draw","toast_draw","draw_tooltip_label","bench_draw","window_draw_export"])assert.match(read(name),/draw_control_surface\(/);
assert.match(read("draw_textfield"),/max\(0, w - 48\)/);assert.match(read("draw_list_header"),/search_tbx, true\)/);
console.log(grids+" wrapped inspector action layouts and 10 additional UI integrations passed.");

// Degree rings preserve the same mathematical rotation as the existing drag actions.
const wheelSource=read("draw_wheel");
const ringEvents=[];
const ring=vm.createContext({
 c_border:1,a_border:.8,c_input_background:2,c_text_tertiary:3,a_text_tertiary:.6,
 min:Math.min,mod_fix:(v,n)=>((v%n)+n)%n,
 lengthdir_x:(r,d)=>r*Math.cos(d*Math.PI/180),
 lengthdir_y:(r,d)=>-r*Math.sin(d*Math.PI/180),
 draw_circle_ext:(...args)=>ringEvents.push(["circle",...args]),
 draw_line_ext:(...args)=>ringEvents.push(["line",...args])
});
vm.runInContext(extract("draw_radial_track",wheelSource),ring);
let rings=0;
for(const rad of [20,23,44]){
 for(const angle of [-1080,-721,-360,-90,-1,0,1,45,90,180,270,359,360,450,1080]){
  ringEvents.length=0;ring.draw_radial_track(100,100,rad,8,angle,true);
  const thumb=ringEvents.at(-1);
  assert.equal(thumb[0],"circle");
  assert(Math.abs(thumb[1]-(100+(rad-3)*Math.cos(angle*Math.PI/180)))<1e-7);
  assert(Math.abs(thumb[2]-(100-(rad-3)*Math.sin(angle*Math.PI/180)))<1e-7);
  assert.equal(thumb[3],5);
  const arcs=ringEvents.filter(e=>e[0]==="line"&&e[5]===8);
  assert.equal(arcs.length,Math.ceil((((angle%360)+360)%360)/8));
  rings++;
 }
}
const toolbar=read("toolbar_draw");
vm.runInContext(extract("toolbar_compact_width",toolbar),sandbox);
let compactCases=0;
for(let count=3;count<=6;count++){
 for(let available=60;available<=820;available+=4){
  const w=sandbox.toolbar_compact_width(available,count,3);
  assert(w>=1&&w<=34);
  assert((w+3)*count<=available);
  compactCases++;
 }
}
assert(toolbar.indexOf('draw_button_label("home/title"')<toolbar.indexOf("toolbar_draw_button(menus[i]"));
assert(!toolbar.includes("aiwid") && !toolbar.includes("action_motionforge_ai_chat"));
assert(toolbar.includes("editor && is_cpp() && rightedge - dx >= 34"));
assert(wheelSource.includes("angle_difference_fix"));
const sky=read("draw_wheel_sky");
for(const token of ["icons.SUN","icons.MOON","icons.ROTATE","rotation_get_time","time_get_rotation","draw_radial_track"])assert(sky.includes(token));
assert(read("tab_properties_environment").includes("if (content_width < 188)"));
assert(read("draw_textfield_group").includes("dragw = min(dragw, max(12, fieldwid / 2))"));
assert(read("tip_draw").includes("keywid"));
assert(read("draw_asset_picker").includes("Draw cell surfaces before the texture batch"));
assert(read("draw_texture_picker").includes("Draw the padded tile surfaces together"));
assert(read("view_draw").includes("if (view = view_second)\n\t\tview_second.title = camname"));
assert(read("menu_snap_settings").includes('draw_environment_number("view/snap/rotate", icons.ROTATE'));
assert(read("popup_about_draw").includes("upstream_created_by"));
console.log(`${rings} degree dial geometry cases; ${compactCases} compact header layouts; semantic UI integration checks passed.`);


