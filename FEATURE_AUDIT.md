# MotionForge functional audit — 2026-12-18

**Release decision: BLOCKED.** This is a targeted reconstruction checkpoint, not a completed product audit or a stable release. Baseline: open draft PR #41 at `8170f4d739117a6a16eb9953786f294ff7103d99` (Alpha 16 candidate); last published tag `v0.1.0-alpha.15`. The GitHub tree inventory contains 12,126 entries; 78 baseline files were selected for detailed reading, plus follow-up dependencies and test sources. Inventory is not a line-by-line review of all 12,126 entries. The source VERSION remains 0.1.0-alpha.15 until an actual versioned release is approved. The product continues to use GML translated by CppGen and the Qt/C++ desktop engine. Changes must live in original sources, never CppGen output.

Scope code: [5c70aa371ac3fd9ca74eac688b1497203820fa71](https://github.com/KBRDevUz/MotionForge/commit/5c70aa371ac3fd9ca74eac688b1497203820fa71). [First run (FAIL)](https://github.com/KBRDevUz/MotionForge/actions/runs/50237945663); [second run (PASS)](https://github.com/KBRDevUz/MotionForge/actions/runs/50238264604), covering native Qt, rig, physics, animation, scene and archive components. 280px screenshot inspection discovered a separate clipping defect; the next commit contains a layout fix and an explicit geometry assertion. Each row below separates source linkage and component evidence from full-product acceptance. PASS means only the specifically described executed test passed; source inspection and synthetic fixtures do not establish real Windows behavior.

| Feature | UI → controller → engine/data | Persistence / render / undo | Actual evidence and full acceptance |
|---|---|---|---|
| Lumi panel | Editor dock → Qt ChatPanel → ConversationView | bounded session history in memory | Contextual response card and native widget regression added; Windows dock acceptance NOT RUN |
| Catalog | composer model picker → discoverModelCatalog → provider API, cached IDs | QSettings catalogs; Windows Credential Manager keys | baseline loopback pagination/401; search/approval loopback regression PASS on second run; real credential-backed provider BLOCKED |
| Free models | model catalog → freeModel → public prompt-only request | provider ID + model ID remembered | test covers free classification, not quotas or live availability; real anonymous request NOT RUN |
| Model reasoning | model metadata → supportsThinking → reasoning_effort | selected effort request only | metadata test; real model support NOT RUN |
| Scene context / effects | track filter → sentTracks → snapshot payload | selection only, not actual effect authoring | privacy/target-filter component tests; full editor NOT RUN |
| Markdown | SafeTranscript → QTextDocument MarkdownNoHTML | view only, remote resource load denied | fixture test; all requested syntax and advanced renderers not implemented |
| UI protocol | decodeLumiResponse → bounded typed data → native cards/tables | no arbitrary actions | schema regression; remaining chart, preview, action and activity types BLOCKED |
| Proposal transaction | response → proposalAllowed → contextual approve → takeResult | native editor validation and undo path documented, not directly exercised here | loopback regression for one-shot result, reject, stale; native timeline mutation/undo NOT RUN |
| Settings general | tab_settings_program → setting actions → settings_save | GML global preferences | inspected controls/action references; settings reset beyond existing paths and new categories incomplete; full acceptance NOT RUN |
| Appearance | tab_settings_interface → action_setting_* | UI scale, fullscreen, theme and related settings | source links exist; DPI, theme and fullscreen GPU tests NOT RUN |
| Controls | tab_settings_controls → existing binding actions | existing persistent settings | manual shortcut editing/restart NOT RUN |
| AI settings | SettingsDialog → QSettings / credentials / discovery | real timeout/history/track limit/shareScene/proposeEdits | reset defaults added; restart/Windows credential lifecycle NOT RUN |
| Native bend IK | tab_frame_editor_ik → tl_supports_ik → tl_update_ik_calculate | existing keyframe values and part matrices | analytic 2-link change; C++ analog passed; GML translation + real editor NOT RUN |
| Generic rig / bones | native Rig.cpp → RigJson → RigCore | no generic bone-editor/history/serialization path demonstrated | renderer-independent FK/IK component PASS; full bone editor BLOCKED |
| Generic IK/FK blend | RigCore.inverseRig / slerp | no general controller, constraints, or timeline binding | component PASS; mob-wide rig integration BLOCKED |
| Imported skinning | tl_update_model_skin → motionforge_mesh_skin → mesh vertex update | imported bind matrices, not editable weight paint | source path observed; GPU deformation and save/reopen NOT RUN |
| Weight painting | RigCore.paint/erase/automaticWeights | no brush editor or weight-buffer commit/history wiring established | component PASS; editor BLOCKED |
| Secondary motion | SecondaryMotion.hpp | prototype only; no full cloth/hair bake and deformation path | component PASS; native authoring BLOCKED |
| Shape/pinned-chain physics | Timeline physics panel → bake request → Physics.cpp → Physics.hpp | bake sample preparation, timeline keys, stable references, history | documented source path; component suite PASS on second run; torque/oriented collider/ragdoll absent; integration NOT RUN |
| Material / shader | Material Studio and ShaderMaterial foundation | existing material channels vs prototype custom shader semantics | foundational contract PASS only; rendering/material persistence NOT RUN |
| Pivot / object hierarchy | timeline hierarchy and properties panels | existing transform channels | native usage and pivot import fidelity NOT RUN |
| Timeline and recovery | existing timeline and project loading | project keyframes/history/recovery documented | runtime undo, redo, crash recovery and corruption test NOT RUN |
| Prisma animation | import converter → animation parser → scalar curves/FPS/end frame | converted timeline | 2 supplied projects sampled through last frame; parser PASS, full visual/audio and save/reopen NOT RUN |
| Prisma textures | asset extraction → external texture resolution / UV conversion | converted material/mesh data | missing textures reported; native visual comparison BLOCKED |
| Mine-imator | startup/editor/import → project_load → load timeline | normal project format | black screen and three real import entry paths NOT RUN |
| Blockbench / mesh | importer and native skin/geometry paths | imported assets | current component/full runtime NOT RUN |
| Render/camera | viewport engine, project render settings and camera timeline | DX11/OpenGL, output PNG/video | source only; actual renderer and headless image comparisons BLOCKED |
| SDK 6 / plugin | Extension Studio → bounded native host protocol | per-project settings, approved actions | source/docs audited; installed plugin and lifecycle NOT RUN |
| Windows setup/uninstall | Inno installer and verify-installer scripts | Windows installation and user data | no installed binary available, clean/upgrade/repair/remove BLOCKED |
| Updates / website | update docs and supported release contract | version channels and release assets | live updater/portal/site integration NOT RUN |

Full application acceptance: **zero rows upgraded to end-to-end PASS solely from source or isolated tests**. This matrix is an evidence-backed subset; more source tracing, engine integration, manual QA and runtime tests are required. See [known issues](docs/audit/KNOWN_ISSUES.md), [release checklist](docs/audit/RELEASE_CHECKLIST.md), and the 17 supporting audit documents in [docs/audit](docs/audit/).
