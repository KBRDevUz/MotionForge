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

assert 'motionforge_prisma_convert(fn, app.project_tempo, setting_project_folder + "/prisma3d")' in asset
convert = filefunc.split("StringType motionforge_prisma_convert(", 1)[1].split("StringType motionforge_shader_import(", 1)[0]
assert "QFileDialog" not in convert, "Prisma converter must not open another folder chooser"
assert "MotionForge::Prisma::convertFile" in convert
assert 'function action_toolbar_shader_import()' in asset
assert 'case "toolbar/file/shader":' in menu
assert "motionforge_shader_import" in filefunc
assert 'toolbar_draw_button("toolbar/edit/preferences"' in toolbar
assert 'tab_show(settings, true)' in toolbar
assert 'export_movie/preview_toggle' in settings
assert 'setting_export_preview' in preview
assert 'weather_has_precipitation(env_weather)' in weather
assert 'weather_mode_contains(env_weather, "rain")' in weather_ui
assert 'mouse_still > 1' not in camera and 'mouse_still > 1' not in rotate
assert 'if (mouse_right_pressed)' in camera and 'if (mouse_right_pressed)' in rotate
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
print("PASS: Prisma auto-import, editable materials, shader submenu, Settings, preview, weather, camera, fullscreen and caption wiring")
