"use strict";
const fs=require("fs"),path=require("path"),assert=require("assert");
const root=path.resolve(__dirname,"../.."),read=p=>fs.readFileSync(path.join(root,p),"utf8");
const native=read("CppProject/UI/AIAssistant.hpp"),registry=read("CppProject/UI/AIProviders.hpp"),gml=read("GmProject/scripts/lumi_agentic/lumi_agentic.gml"),workflow=read(".github/workflows/motionforge-windows-release.yml");
const host=read("CppProject/Gml/FileFunc.cpp"),window=read("CppProject/AppWindow.cpp"),step=read("GmProject/scripts/app_event_step/app_event_step.gml");
assert(native.includes("class ChatPanel : public QWidget")&&!native.includes("class ChatDialog"));
assert(host.includes("addDockWidget(Qt::RightDockWidgetArea")&&host.includes("Qt::Key_L")&&!host.includes("AI::ChatDialog"));
assert(window.includes("d3dWidget->winId()")&&window.includes("PrepareRender()"));
assert(native.includes("filteredScene()")&&native.includes("proposalAllowed")&&native.includes("sentSnapshot!=snapshotText"));
assert(native.includes("visibleLumiStream(streamed)")&&native.includes("renderUiBlocks(response)"));
assert(native.includes("MarkdownNoHTML")&&native.includes("loadResource(int,const QUrl&)")&&native.includes("parseUiProtocol")&&native.includes("insertCard"));
for(const p of ["ollama","lmstudio","llamacpp","aihorde","kilo","grexlabs","jarvisclaw","custom"])assert(registry.includes('"'+p+'"'));
assert(registry.includes("ManualRedirectPolicy")&&registry.includes("parseModelList")&&registry.includes("discoverModels"));
assert(native.includes("CredWriteW")&&native.includes("CredReadW")&&native.includes('authorizedRequest(url,p,key)'));
assert(gml.includes("ai_scene_effect(tl)")&&gml.includes("Editor / Timeline")&&gml.includes("project_video_width"));
assert(gml.includes("lumi_project_epoch")&&gml.includes("ai_scene_has_keys")&&step.includes("ai_panel_tick()"));
assert(!fs.existsSync(path.join(root,"CppProject/Gml/PluginFunc.cpp")));
assert(workflow.includes("refs/heads/release/motionforge-v")&&!workflow.includes("pull_request:"));
for(const [file, needles] of Object.entries({
  render_free:["surface_free(surface)","surface_select = null","render_target = null"],
  project_reset:["project_render_pass = e_render_pass.COMBINED","render_fx_done = false"],
  project_load_update:["render_world_changed()","render_list_default_update = true"],
  project_load_project:["project_video_width < 1","project_tempo <= 0"],
  view_draw:["surface_exists(view.surface)","Viewport unavailable"],
  window_draw_startup:["settings/category/back","settings/section/","motionforge_ai_settings_page"]
})) { const content=read("GmProject/scripts/"+file+"/"+file+".gml");for(const needle of needles)assert(content.includes(needle),file+": "+needle); }
console.log("Lumi dock, provider routing, guarded context, UI protocol, settings and viewport invalidation source contracts passed.");
const modal=read("CppProject/AppHandler.cpp"),gl=read("CppProject/Render/GLWidget.cpp"),fb=read("CppProject/Render/FrameBuffer.cpp"),surf=read("CppProject/Asset/Surface.cpp");
const dialog=modal.slice(modal.indexOf("int AppHandler::ExecDialog"),modal.indexOf("void AppHandler::SetKeyDown"));
assert(!dialog.includes("->grabWindow(")&&dialog.includes("frame->ToImage()"));
assert(dialog.includes("stepTimer.stop()")&&dialog.includes("blocked = wasBlocked")&&dialog.includes("stepTimer.start(0"));
assert(gl.indexOf("if (!widgetRender || App->blocked)")<gl.indexOf("GFX->ResetTextureBindings()",gl.indexOf("void GLWidget::paintGL")));
assert(window.includes("WA_NoSystemBackground")&&window.includes("WA_OpaquePaintEvent")&&window.includes("setAutoFillBackground(false)"));
assert(fb.includes("FAILED(mapped) || !texRes.pData")&&fb.includes("copyHeight")&&fb.includes("GL_READ_FRAMEBUFFER_BINDING"));
assert(surf.includes("img.isNull() || !frameBuffer"));
assert(!host.includes("QFileDialog::getExistingDirectory("));
console.log("Modal pause, framebuffer readback, swapchain presentation and native file-dialog source contracts passed.");

assert(native.includes("lumiUnifiedModel")&&!native.includes("controls->addRow(\"Provider\""));
assert(native.includes("cachedModels(p).contains(selectedModel)")&&native.includes("debounce.setInterval(650)")&&native.includes("secret!=apiKey(active)"));
assert(registry.includes("addCustomProvider")&&registry.includes("eraseCustomProvider")&&registry.includes("lastSync/"));
console.log("Unified selector, verified model routing, debounce and custom profile contracts passed.");


assert(native.includes("expandSceneMentions(scene,mentions)")&&native.includes("sceneMentionsPresent(sentTracks,mentions)"));
assert(gml.includes("json_string_encode(modelroot)")&&gml.includes("json_string_encode(parentid)")&&gml.includes("var canedit = tl.selected && !tl.lock"));
console.log("Explicit track/model-group attachment and read-only authority contracts passed.");

// Execute the native GML numeric channel functions in an isolated JavaScript
// fixture. This verifies routing and bounds; the engine integration is still
// independently compiled by the GML translator and Windows build.
{
  const vm=require("vm");
  const symbols=new Proxy({}, {get:(_,key)=>key});
  const instance_exists=x=>x!==null&&x!==undefined;
  const sandbox={e_value:symbols,e_value_type:symbols,e_tl_type:symbols,instance_exists,abs:Math.abs,
    array_contains:(a,x)=>a.includes(x),string_pos:(a,b)=>b.indexOf(a)+1,string_copy:(s,i,l)=>s.slice(i-1,i-1+l),
    string_length:s=>s.length};
  const code=["ai_scene_mapped_channel","ai_scene_properties","ai_scene_channel","ai_scene_bounded"].map(name=>{
    const start=gml.indexOf("function "+name+"("),end=gml.indexOf("\nfunction ",start+1);
    assert(start>=0);return gml.slice(start,end<0?undefined:end);
  }).join("\n");
  sandbox.ai_scene_mapped_effect=()=>""; sandbox.ai_scene_effect=()=>"";
  vm.createContext(sandbox);vm.runInContext(code,sandbox);
  const track=(type,flags,properties={})=>({type,value_type:flags,value:properties,lock:false});
  const light=track("POINT_LIGHT",{LIGHT:true});
  assert.equal(sandbox.ai_scene_channel(light,"light/range")[0],"LIGHT_RANGE");
  assert.equal(sandbox.ai_scene_channel(light,"light/spot.cone"),null);
  light.value_type.SPOTLIGHT=true;
  assert.equal(sandbox.ai_scene_channel(light,"light/spot.cone")[0],"LIGHT_SPOT_RADIUS");
  light.lock=true;
  assert.equal(sandbox.ai_scene_channel(light,"light/range"),null);
  assert.equal(sandbox.ai_scene_channel(light,"light/range",true)[0],"LIGHT_RANGE");
  const part=track("MODEL_PART",{TRANSFORM_BEND:true},{IK_TARGET:{},IK_TARGET_ANGLE:null});
  part.model_part={ik_supported:true};
  assert.equal(sandbox.ai_scene_channel(part,"rig/ik.blend")[0],"IK_BLEND");
  assert.equal(sandbox.ai_scene_channel(part,"rig/ik.pole_offset"),null);
  part.value.IK_TARGET_ANGLE={};
  assert.equal(sandbox.ai_scene_channel(part,"rig/ik.pole_offset")[0],"IK_ANGLE_OFFSET");
  part.model_part.ik_supported=false;
  assert.equal(sandbox.ai_scene_channel(part,"rig/ik.blend"),null);
  for(const [prop,valid,invalid] of [["rig/ik.blend",.5,1.01],["light/spot.cone",150,151],["light/range",50,0],["camera/fov",170,171],["timeline/bend.x",180,181]])
    {assert(sandbox.ai_scene_bounded(prop,valid));assert(!sandbox.ai_scene_bounded(prop,invalid));}
  console.log("Lumi native light and IK channel routing, bounds, and locked read-only attachment fixture passed.");
}

// Timeline context is actual scene metadata, and the provider scope is unchanged.
assert(native.includes("keyframeRange") && native.includes("directorRange") && native.includes("Character Studio"));

assert(native.includes("presentSceneTokens(draft,mentionTokens.values())")&&!native.includes('setObjectName("lumiSceneAttachment")'));
assert(native.includes("QEvent::ShortcutOverride")&&native.includes("Qt::KeypadModifier")&&native.includes("QLineEdit::returnPressed,dialog,attach"));
assert(native.includes('requestContext.insert("characterPresets"')&&native.includes('requestContext.insert("mentions",bound)'));
console.log("Inline mentions, Enter routing and local rig catalogue request metadata contracts passed.");
assert(host.includes("lumiRestorePending")&&host.includes("lumiTryRestoreEditorFocus()")&&host.includes("inside(old)!=inside(now)"));
assert(host.includes("motionforge_character_preset_select")&&gml.includes('command[?"characterPreset"]')&&gml.includes("character_preset_import(preset,attachid)")&&gml.includes("character_motion_apply(group,")&&gml.includes("array_contains(selected,attachid)"));
console.log("Deferred focus restoration and approved preset import source contracts passed.");
