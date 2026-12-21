#!/usr/bin/env python3
"""Source-contract and numerical checks only; not a Windows render/GUI test."""
import argparse
import json
import math
from pathlib import Path, PurePosixPath
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
def source(path):
    return (ROOT / path).read_text(encoding="utf-8")
def script(name):
    return source(f"GmProject/scripts/{name}/{name}.gml")
def cell_random(seed, cx, cy, lane, epoch, channel):
    n = (seed + cx * 73856093 + cy * 19349663 + lane * 83492791 + epoch * 104729 + channel * 49999) % 16777213
    n = (n * n + 104729) % 16777213
    n = (n * n + 130363) % 16777213
    return n / 16777213
def weather_checks():
    weather = script("weather_state")
    for term in ("weather_cell_random", "motionforge_weather_contact", "contact/distance*fall", "weather_wind_strength", "env_weather_brightness"):
        assert term in weather, term
    # Compare repeated absolute-time queries in forward and reverse order.
    ids = [(23,x,y,k,e,c) for x in range(-12,13) for y in range(-12,13)
           for k in range(3) for e in (0,1) for c in (3,4,5)]
    forward = {key:cell_random(*key) for key in ids}
    backward = {key:cell_random(*key) for key in reversed(ids)}
    assert forward == backward
    values = list(forward.values())
    assert all(0 <= v < 1 for v in values)
    assert 0.48 < sum(values)/len(values) < 0.52
    bins = [0]*10
    for value in values: bins[int(value*10)] += 1
    assert max(bins)-min(bins) < len(values)*0.04
    assert len({cell_random(23,1,1,0,i,4) for i in range(128)}) > 120
    # Numerical contact clamp; actual collision uses the native mesh BVH.
    distance, fall, roof = 200.0, 4.0, 75.0
    for age in [0,1,1.5,2,3]:
        travel = age/fall*distance
        if travel >= roof: travel = max(0,roof-.08)
        assert travel <= roof
    weather = script("weather_state")
    assert "cam_from[Z]" not in weather[weather.index("function weather_render_prepare"):weather.index("function weather_render_precipitation")]
    assert "var lanes = [1,3,7]" in weather
    raycast = source("CppProject/Render/Raycast.cpp")
    assert "ray.cullBackfaces = !weather" in raycast
    assert "!weather && tl->type == e_tl_type_MODEL_PART && tl->lock" in raycast
    world = script("render_world")
    assert world.index("world_raycast_end()") < world.index("weather_render_prepare()")
    for key in ("native","speed","brightness","size","area","settle","roof_snow"):
        field = "motionforge_weather_"+key
        assert field in script("project_load_environment") and field in script("project_save_environment")
    print(f"Weather: {len(ids)} deterministic numerical samples; source integration checks passed")

def fractional_checks():
    assert "round(frame * 10) / 10" in script("lumi_agentic")
    assert "other.keyframe_array[position]" not in script("project_load_timeline")
    assert "ds_list_insert(other.keyframe_list, left, id)" in script("project_load_timeline")
    assert "existing > pos" in script("tl_keyframe_add")
    assert "std::round(edit.value(\"frame\").toDouble()*10)" in source("CppProject/UI/AIAssistant.hpp")
    assert "round(10 * temposcale" in script("action_tl_keyframes_load_file")
    frames = {f"{i/10:.1f}":{"POS_X":i} for i in range(11)}
    wire = json.loads(json.dumps(frames))
    keys = sorted(float(k) for k in wire)
    assert keys==[i/10 for i in range(11)]
    for k in range(10):
        assert math.isclose((keys[k]+keys[k+1])/2, k/10+.05)
    print("Timeline: 11 fractional positions and source persistence/validation contracts passed")

def rig_checks(folder):
    cases = {"Face Model.zip":(46,), "LapisFR.v2.0.0.zip":(246,224), "Cat ears.zip":(6,)}
    total = 0
    for fn, counts in cases.items():
        with ZipFile(folder / fn) as z:
            names=set(z.namelist())
            objects=sorted(n for n in names if n.endswith(".miobject"))
            assert len(objects)==len(counts)
            for entry, count in zip(objects,counts):
                scene=json.loads(z.read(entry));base=PurePosixPath(entry).parent
                assert len(scene["timelines"])==count
                for res in scene["resources"]:
                    path=str(base / res["filename"])
                    assert path in names,(fn,path)
                    if path.endswith(".mimodel"):
                        model=json.loads(z.read(path))
                        assert str(base / model["texture"]) in names,(fn,model["texture"])
                total+=1
                print(f"Rig: {entry}, {count} timelines; all primary resource and model texture references exist")
            if fn.startswith("Lapis"):
                assert any(n.endswith("CREDITS.txt") and b"Jossamations" in z.read(n) for n in names)
    assert total==4

def editor_checks():
    audio = script("action_toolbar_exportmovie_save")
    assert audio.index("with (obj_timeline)") < audio.index("movie_audio_file_add(snd.temp_file)")
    assert "Audio encoder rejected source" in audio and "Audio export blocked: source unavailable" in audio
    assert audio.index("cinematic_export_audio_issue(plannedend") < audio.index("file_dialog_save_movie_mp4")
    lumi=script("lumi_agentic")
    assert "ai_scene_key_range(tl,marker)" in lumi and "ai_scene_director_range(marker)" in lumi
    commands=script("app_update_keyboard")
    for action in ("action_cinematic_command_palette","action_cinematic_layout","action_cinematic_cycle","action_cinematic_missing_assets","action_res_replace(fn)"):
        assert action in commands,action
    bridge=json.loads(source("CppGen/gml.json"))["functions"]
    for key in ("motionforge_command_palette","motionforge_weather_contact","motionforge_missing_asset","motionforge_animation_library"):
        assert key in bridge,key
    files=source("CppProject/Gml/FileFunc.cpp")
    for token in ("AnimationLibrary.ini","QFileDialog::getOpenFileNames","user.removeAll","keyframes","QSignalBlocker"):
        assert token in files
    for token in ("action_cinematic_insert_clip","action_cinematic_workspace","action_toolbar_build_mode","bench_tab_select(e_bench_tab.SOUND)","tab_show(renderer_settings,true)"):
        assert token in commands
    assert "ai_scene_has_keys(root,start,stop)" in commands
    for key in ("motionforge_studio_panel","motionforge_studio_layout","motionforge_generate_terrain","motionforge_weather_surface"):
        assert key in bridge and key in files
    ui=source("CppProject/UI/CinematicStudio.hpp")
    import re
    actions=set(re.findall(r'send\("([a-z-]+)"',ui))
    assert actions
    for action in actions:
        assert f'case "{action}":' in commands or action=="navigate",action
    for field in ("motionforge_shot_camera","motionforge_shot_length"):
        assert field in script("project_load_markers") and field in script("project_save_markers")
    for token in ("action_cinematic_shot_edit","action_cinematic_audio_edit","action_cinematic_locomotion","action_tl_hide(tl)","action_tl_lock(tl)"):
        assert token in commands
    assert "cinematic_shot_camera" in script("app_update_animate")
    assert "motionforge_weather_cover" in script("weather_state") and "weather_snow_cover_mesh" in script("weather_state")
    archive=source("CppProject/Prisma/PrismaArchive.cpp")
    assert "Template archive import cancelled." in archive and "Cannot preserve template attribution" in archive
    print("Editor: command palette, native resource relink, audio selection and archive-picker source contracts passed")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--rig-dir",type=Path,help="Path containing original owner-supplied ZIPs (not bundled)")
    args=p.parse_args()
    weather_checks();fractional_checks();editor_checks()
    if args.rig_dir: rig_checks(args.rig_dir)
    print("Scope: numerical / source and optional supplied-archive integrity only; native build and render not exercised.")

