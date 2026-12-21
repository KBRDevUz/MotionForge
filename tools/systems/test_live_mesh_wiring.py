#!/usr/bin/env python3
"""Source wiring checks; does not replace CppGen, native UI or GPU acceptance."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
def read(path):
    return (ROOT / path).read_text(encoding="utf-8")
def gml(name):
    return read(f"GmProject/scripts/{name}/{name}.gml")
bridge = json.loads(read("CppGen/gml.json"))["functions"]
render = read("CppProject/Gml/RenderFunc.cpp")
for name in ("motionforge_mesh_live_prepare", "motionforge_mesh_live_collision", "motionforge_mesh_live_reset", "motionforge_mesh_live_step"):
    assert name in bridge and name in render
assert len(bridge["motionforge_mesh_motion_setup"]["args"]) == 4
assert "pose.positions,host" in render
assert "solver.evaluate(points,host" in render
assert "applyMotionVertices(buffer,source,topology.corners,local)" in render
matrix = gml("tl_update_matrix")
assert matrix.index("rig_live_evaluate(usepaths)") < matrix.index("tl_update_model_skin(live && finalpass)") < matrix.index("tl_update_mesh_live()")
skin = gml("tl_update_model_skin")
assert "(live && livepass && model_mesh_motion_active)" in skin
assert "!(live && livepass)" in skin
for name in ("tl_event_destroy", "tl_update_model_shape"):
    assert "motionforge_mesh_live_reset(id)" in gml(name)
commands = gml("app_update_keyboard")
assert '"MFL1:"' in commands and "mesh_live_fallback" in commands
assert "hist.rig_limit_before" in commands and "limitDegrees" in commands
assert "model_mesh_motion_payload" in gml("project_save_timeline")
assert "rig_ik_limit" in gml("project_load_timeline") and "rig_ik_limit" in gml("project_save_timeline")
movie = gml("action_toolbar_exportmovie_save")
assert movie.index("mesh_motion_is_live") < movie.index("file_dialog_save_movie_mp4")
sky = gml("env_sky_update")
assert "env_weather_seed+layer*7919" in sky and "offsets[layer]" in sky
assert "floor(cam_from[X]/size)" in sky
assert "env_sky_clouds_final, env_clouds_alpha" in gml("render_world_sky_clouds_fast")
prisma = read("CppProject/Prisma/PrismaModel.cpp")
assert "canonicalSkinBinding(sourceIds,source->bindPoses)" in prisma
assert "canonicalSkinWeights(influence.bones,influence.weights,binding)" in prisma
print("PASS: live solver/native vertex-buffer wiring, lifecycle, persistent limit, export guard, cloud path and Prisma binding source contracts")
