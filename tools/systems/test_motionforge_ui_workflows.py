#!/usr/bin/env python3
"""Lightweight source-wiring regression checks for editor user journeys.

These checks are not a substitute for native Windows, DX11 and OpenGL QA.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def read(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")


asset = read("GmProject/scripts/asset_prepare_import/asset_prepare_import.gml")
filefunc = read("CppProject/Gml/FileFunc.cpp")
menu = read("GmProject/scripts/list_init_context_menu/list_init_context_menu.gml")
toolbar = read("GmProject/scripts/toolbar_draw/toolbar_draw.gml")
settings = read("GmProject/scripts/tab_settings_program/tab_settings_program.gml")
preview = read("GmProject/scripts/window_draw_export/window_draw_export.gml")
weather = read("GmProject/scripts/render_weather/render_weather.gml")
weather_ui = read("GmProject/scripts/tab_weather/tab_weather.gml")
camera = read("GmProject/scripts/camera_control_move/camera_control_move.gml")
rotate = read("GmProject/scripts/camera_control_rotate/camera_control_rotate.gml")
title = read("GmProject/scripts/app_update_caption/app_update_caption.gml")

assert 'motionforge_prisma_convert(fn, openproject ? 0 : app.project_tempo, motionforge_prisma_workspace_root())' in asset
convert = filefunc.split("StringType motionforge_prisma_convert(", 1)[1].split("StringType motionforge_shader_import(", 1)[0]
# Only the missing-texture resolver may offer a native, optional directory picker.
assert convert.count("QFileDialog picker") == 1
assert "if (!textureFolderAsked)" in convert and "textureFolderAsked=true" in convert
assert "if (!App->headless)" in convert and "if (textureFolder.isEmpty()) return {};" in convert
assert "MotionForge::Prisma::convertFile(filename.QStr(), root, targetFps, resolver, textureResolver)" in convert
assert "MotionForge::Prisma::convertFile" in convert
assert 'function action_toolbar_shader_import()' in asset
assert 'case "toolbar/file/shader":' in menu
assert "motionforge_shader_import" in filefunc
assert 'draw_button_label("home/title"' in toolbar
assert 'window_state = "startup"' in toolbar
assert 'window_state = "home_settings"' in read("GmProject/scripts/window_draw_startup/window_draw_startup.gml")
assert 'draw_checkbox("settings/export_preview"' in settings
assert 'setting_export_preview = !setting_export_preview' in settings
# Storage must use the native folder dialog and commit only an accepted writable directory.
storage = filefunc.split("StringType motionforge_choose_project_folder(", 1)[1].split("StringType get_save_filename_ext(", 1)[0]
assert "QFileDialog::Directory" in storage and "QFileDialog::ShowDirsOnly" in storage
assert "DontUseNativeDialog" not in storage
assert "QDialog::Accepted" in storage and "!info.isWritable()" in storage
assert "motionforge_choose_project_folder(setting_project_folder)" in settings
assert 'chosen != "" && directory_exists_lib(chosen)' in settings
assert "action_setting_project_folder(chosen)" in settings

assert 'export_preview_visible = setting_export_preview' in read("GmProject/scripts/export_start/export_start.gml")
assert 'export_preview_visible' in preview
assert 'render_weather_enabled = false' in read("GmProject/scripts/render_start/render_start.gml")
assert 'render_weather()' not in read("GmProject/scripts/render_world/render_world.gml")
assert 'tab_weather()' not in read("GmProject/scripts/tab_properties_environment/tab_properties_environment.gml")
assert 'motionforge_particle_preset()' not in toolbar
assert 'case e_bench_tab.PARTICLE_SPAWNER:  type = e_temp_type.PARTICLE_SPAWNER' in read('GmProject/scripts/bench_tab_select/bench_tab_select.gml')
assert 'action_motionforge_ai_chat()' not in toolbar
assert 'mouse_still > 1' not in camera and 'mouse_still > 1' not in rotate
for control in (camera, rotate):
    assert 'if (!window_has_focus())' in control
    assert 'if (mouse_right_pressed || mouse_left_pressed || abs(mx) > 96 || abs(my) > 96)' in control
assert 'var cap = "MotionForge"' in title
assert 'version' not in title.lower()
material = read("GmProject/scripts/tab_frame_editor_material/tab_frame_editor_material.gml")
fullscreen = read("CppProject/AppWindow.cpp")
assert 'importedshape.type = "motionforge_mesh"' in material
materialmaps = read("GmProject/scripts/tab_frame_editor_texture_material/tab_frame_editor_texture_material.gml")
normalmaps = read("GmProject/scripts/tab_frame_editor_texture_normal/tab_frame_editor_texture_normal.gml")
assert 'sliders = true' in materialmaps and 'tl_edit.model_part.shape_list' in materialmaps
assert 'e_temp_type.MODEL_PART' not in materialmaps and 'e_temp_type.MODEL_PART' not in normalmaps
assert 'setting_advanced_mode && !prisma_material' in material
assert fullscreen.index('releaseAndReset(d3dRTV);') < fullscreen.index('d3dSwapchain->ResizeBuffers(')
assert fullscreen.index('d3dSwapchain->ResizeBuffers(') < fullscreen.index('surface->Resize(InterfaceSize());')
# Native appearance must propagate from a transform-only Prisma node to its mesh children.
converter = read("CppProject/Prisma/PrismaModel.cpp")
inheritance = read("GmProject/scripts/tl_update_matrix/tl_update_matrix.gml")
load_update = read("GmProject/scripts/project_load_update/project_load_update.gml")
assert '"prisma_material_inherit_v2",true' in converter
assert 'values.insert("TEXTURE_OBJ",diffuseId)' not in converter
assert 'values.insert("TEXTURE_NORMAL_OBJ",normalId)' not in converter
assert 'inherit_texture = true' in load_update and 'prisma_material_inherit_v2 = true' in load_update
assert 'lastmattex != value_inherit[e_value.TEXTURE_MATERIAL_OBJ]' in inheritance
assert 'lastnormtex != value_inherit[e_value.TEXTURE_NORMAL_OBJ]' in inheritance
assert 'inhmattex' in inheritance and 'inhnormtex' in inheritance
assert 'tl_camera_effects_reset()' in inheritance
texture_menu = read("GmProject/scripts/list_init/list_init.gml")
assert 'tl_edit.type = e_temp_type.MODEL_PART' not in texture_menu
assert 'action_tl_frame_model_tex_browse' in texture_menu
for suffix in ("", "_material", "_normal"):
    helper = f"temp_get_model_tex{suffix}_preview"
    assert "return texobj.texture" in read(f"GmProject/scripts/{helper}/{helper}.gml")
shape_loader = read("GmProject/scripts/model_file_load_shape/model_file_load_shape.gml")
assert 'vert[|3]*prisma_u_scale, vert[|4]*prisma_v_scale' in shape_loader
assert 'model_file_load_texture(texture_name, res, !prisma_uv)' in shape_loader
renderer = read("GmProject/scripts/render_world_model_part/render_world_model_part.gml")
assert 'if (!app.project_render_material_maps)' in renderer
assert 'shader_uniform_normal_strength = 0' not in renderer
assert 'tl_update_values()' in read("GmProject/scripts/tl_value_set_done/tl_value_set_done.gml")
assert 'render_effects = view.effects' in read("GmProject/scripts/view_update_surface/view_update_surface.gml")
assert 'owner = app.view_main || owner = app.view_second' in read("GmProject/scripts/render_start/render_start.gml")
assert 'other.view_main.camera = id' in read("GmProject/scripts/project_load/project_load.gml")
assert '"view_main_camera",preferredCamera' in converter
print("PASS: Prisma auto-import, appearance inheritance, texture browsing, render/effects, shader submenu, Home settings, preview, particle retirement, camera, fullscreen and caption wiring")

# Issue #14: both startup paths use the same source routing, and audio
# is associated by native resource ID without silently guessing a match.
startup = read("GmProject/scripts/window_draw_startup/window_draw_startup.gml")
popup = read("GmProject/scripts/popup_startup_draw/popup_startup_draw.gml")
for kind in ("mineimator", "prisma", "blockbench"):
    assert f'startup_open_source("{kind}")' in startup and f'startup_open_source("{kind}")' in popup
assert 'result = action_toolbar_open(fn)' in startup and 'result = asset_load(fn)' in startup
assert 'sourcePathAllowed' in converter and 'motionforge-conversion-report.json' in converter and 'soundResourceIds.contains(canonical)' in converter
assert converter.index('buildTimelines(root,modelTemplate,triangles>0);') < converter.index('Register tagged audio first')
assert 'Associate Prisma3D audio' in convert and 'Leave unassigned' in convert
assert 'unassignedAudioTracks' in converter
print("PASS: Issue #14 source routing, audio association and deduplicated resources")

# A failed authenticated binary asset request retries the actual public URL,
# not API JSON metadata; the transfer's existing URL/size/checksum guards remain.
updater = read("CppProject/Update/UpdateNetwork.cpp")
assert 'publicFallbackUrl : requestUrl' in updater
for asset_name in ("manifest", "package", "setup"):
    assert f'this, publicAssetUrl(release, release.{asset_name})' in updater
assert 'canAuthorize(url) && !accessToken.isEmpty()' in updater
assert 'received != expected' in updater
print("PASS: updater public asset fallback wiring")


# All settings destinations map to live preferences or an existing native manager.
import re
home = read("GmProject/scripts/window_draw_startup/window_draw_startup.gml")
names = re.search(r'var names = \[(.*?)\];', home).group(1)
assert len(re.findall(r'"[^"]+"', names)) == 19
order = re.search(r'var order = \[(.*?)\];', home).group(1)
assert sorted(map(int,order.split(","))) == [n for n in range(20) if n != 10]
assert 'motionforge_ai_settings_page' not in home and 'motionforge_ai_settings_page(IntType page)' not in filefunc
for label in ('settings/animation_reset','settings/rig_reset','settings/physics_reset','settings/materials_reset'):
    assert label in home
assert 'setting_physics_bake_frames = clamp' in read("GmProject/scripts/settings_load/settings_load.gml")
assert 'json_save_var("physics_bake_frames", setting_physics_bake_frames)' in read("GmProject/scripts/settings_save/settings_save.gml")
assert 'physics_timeline_init(false)' in read("GmProject/scripts/physics_timeline_load/physics_timeline_load.gml")
print("PASS: 19 visible settings destinations, native page routing and physics preference persistence wiring")

