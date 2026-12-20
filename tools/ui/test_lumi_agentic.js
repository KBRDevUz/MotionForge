"use strict";
const fs=require("fs"),path=require("path"),assert=require("assert");
const root=path.resolve(__dirname,"../.."),read=p=>fs.readFileSync(path.join(root,p),"utf8");
const native=read("CppProject/UI/AIAssistant.hpp"),registry=read("CppProject/UI/AIProviders.hpp"),gml=read("GmProject/scripts/lumi_agentic/lumi_agentic.gml"),workflow=read(".github/workflows/motionforge-windows-build.yml");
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
assert(!/^  publish:/m.test(workflow)&&workflow.includes("feature/lumi-agentic-native-refactor"));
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
