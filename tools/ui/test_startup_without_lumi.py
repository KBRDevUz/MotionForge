#!/usr/bin/env python3
"""Source contract for one top-level loading window and removal of the embedded AI runtime."""
from pathlib import Path
import json
import unittest
ROOT = Path(__file__).resolve().parents[2]
def read(path): return (ROOT / path).read_text(encoding="utf-8")
def script(name): return read(f"GmProject/scripts/{name}/{name}.gml")
class StartupAndRemovalTest(unittest.TestCase):
    def test_one_loading_window(self):
        cpp = read("CppProject/AppHandler.cpp")
        self.assertNotIn("QSplashScreen", cpp)
        self.assertNotIn("splash->", cpp)
        self.assertIn("AddWindow(QStyle::alignedRect", cpp)
        loader = script("minecraft_assets_load_startup")
        self.assertIn("if (!is_cpp())", loader)
        self.assertIn("window_set_size(load_assets_width, load_assets_height)", loader)
        size_update = read("CppProject/AppWindow.cpp").split("void AppWindow::UpdateSize()", 1)[1].split("QSize AppWindow", 1)[0]
        self.assertNotIn("singleShot", size_update)
        self.assertIn("if (!isVisible() || isMinimized())", size_update)
        self.assertIn('load_assets_stage = "exit"', script("window_draw_load_assets"))
    def test_no_editor_assistant(self):
        cpp = read("CppProject/Gml/FileFunc.cpp")
        source = [cpp, read("CppGen/gml.json"), script("app_event_step"),
                  script("toolbar_draw"), script("app_startup"), script("project_reset"),
                  script("tab_settings_program"), script("window_draw_startup"),
                  script("app_update_keyboard"), read("GmProject/Mine-imator.yyp")]
        for s in source:
            for forbidden in ("motionforge_ai_", "lumi_agentic", "lumi_project_epoch", "lumiDock", "AIAssistant.hpp", "case \"lumi\""):
                self.assertNotIn(forbidden, s)
        for path in ("CppProject/UI/AIAssistant.hpp", "CppProject/UI/AIProviders.hpp",
                     "CppProject/UI/LumiProtocol.hpp", "GmProject/scripts/lumi_agentic/lumi_agentic.gml"):
            self.assertFalse((ROOT / path).exists(), path)
        json.loads(read("CppGen/gml.json"))
        native = script("scene_key_edit")
        for name in ("ai_scene_has_keys", "ai_scene_write_keys", "ai_scene_channel"):
            self.assertIn("function " + name + "(", native)
        self.assertIn("scripts/scene_key_edit/scene_key_edit.yy", read("GmProject/Mine-imator.yyp"))
        self.assertNotIn("motionforge_ai_", native)
if __name__ == "__main__":
    unittest.main()
