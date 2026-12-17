"use strict";
const fs=require("fs"),path=require("path"),assert=require("assert");
const root=path.resolve(__dirname,"../.."),read=p=>fs.readFileSync(path.join(root,p),"utf8");
const native=read("CppProject/UI/AIAssistant.hpp"),registry=read("CppProject/UI/AIProviders.hpp"),gml=read("GmProject/scripts/plugin_sdk/plugin_sdk.gml"),plugins=read("CppProject/Gml/PluginFunc.cpp"),workflow=read(".github/workflows/motionforge-windows-build.yml");
const host=read("CppProject/Gml/FileFunc.cpp"),window=read("CppProject/AppWindow.cpp"),step=read("GmProject/scripts/app_event_step/app_event_step.gml");
assert(native.includes("class ChatPanel : public QWidget")&&!native.includes("class ChatDialog"));
assert(host.includes("addDockWidget(Qt::RightDockWidgetArea")&&host.includes("Qt::Key_L")&&!host.includes("AI::ChatDialog"));
assert(window.includes("d3dWidget->winId()")&&window.includes("PrepareRender()"));
assert(native.includes("filteredScene()")&&native.includes("proposalAllowed")&&native.includes("sentSnapshot!=snapshotText"));
assert(native.includes("MarkdownNoHTML")&&native.includes("loadResource(int,const QUrl&)")&&native.includes("parseUiProtocol")&&native.includes("insertCard"));
for(const p of ["ollama","lmstudio","llamacpp","aihorde","kilo","grexlabs","jarvisclaw","custom"])assert(registry.includes('"'+p+'"'));
assert(registry.includes("ManualRedirectPolicy")&&registry.includes("parseModelList")&&registry.includes("discoverModels"));
assert(native.includes("CredWriteW")&&native.includes("CredReadW")&&native.includes('authorizedRequest(url,p,key)'));
assert(gml.includes("ai_scene_effect(tl)")&&gml.includes("Editor / Timeline")&&gml.includes("project_video_width"));
assert(gml.includes("sdk_project_epoch")&&gml.includes("plugin_sdk_has_keys")&&step.includes("ai_panel_tick()"));
assert(!plugins.includes("Preview local SDK")&&!plugins.includes("Local developer preview"));
assert(!/^  publish:/m.test(workflow)&&workflow.includes("feature/lumi-agentic-native-refactor"));
for(const [file, needles] of Object.entries({
  render_free:["surface_free(surface)","surface_select = null","render_target = null"],
  project_reset:["project_render_pass = e_render_pass.COMBINED","render_fx_done = false"],
  project_load_update:["render_world_changed()","render_list_default_update = true"],
  project_load_project:["project_video_width < 1","project_tempo <= 0"],
  view_draw:["surface_exists(view.surface)","Viewport unavailable"],
  window_draw_startup:["settings/mobile/","settings.category[i].show"]
})) { const content=read("GmProject/scripts/"+file+"/"+file+".gml");for(const needle of needles)assert(content.includes(needle),file+": "+needle); }
console.log("Lumi dock, provider routing, guarded context, UI protocol, settings and viewport invalidation source contracts passed.");
