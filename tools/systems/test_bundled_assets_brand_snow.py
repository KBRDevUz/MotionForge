#!/usr/bin/env python3
"""Real shipped archive integrity + numerical billboard + export wiring checks.
Does not claim native Windows, GPU, or end-to-end timeline validation."""
import hashlib
import json
import math
import random
import re
import zipfile
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUNDLE = ROOT / "GmProject/datafiles/Data/CharacterPresets"

def script(name):
    return (ROOT / "GmProject/scripts" / name / (name + ".gml")).read_text()

def decode(value):
    return json.loads('"' + value + '"')

manifest = json.loads((BUNDLE / "manifest.json").read_text())
header = (ROOT / "CppProject/UI/CharacterPresets.hpp").read_text()
inc = (ROOT / "CppProject/UI/AssetPackEntries.inc").read_text()
packs = {}
for item in manifest:
    f = BUNDLE / item["file"]
    assert f.stat().st_size == item["bytes"]
    assert hashlib.sha256(f.read_bytes()).hexdigest() == item["sha256"]
    assert item["sha256"] in header and item["sourceSha256"] in header
    z = zipfile.ZipFile(f)
    assert z.testzip() is None and len(z.namelist()) == item["members"]
    assert all(Path(n).suffix.lower() in {".miobject", ".mimodel", ".miframes", ".png", ".txt"} for n in z.namelist())
    assert all(".." not in Path(n).parts and not n.startswith("/") for n in z.namelist())
    packs[item["pack"]] = z
assert len(packs) == 7 and len(packs["school"].namelist()) == 4
pattern = r'makePackPreset\("([^"]+)","([^"]+)",(?:QString::fromUtf8\(u8)?"(?:\\.|[^"\\])*"\s*\)?,(?:QString::fromUtf8\(u8)?"((?:\\.|[^"\\])*)"\s*\)?,"([^"]+)"'
rows = [(pack, id, decode(entry), kind) for pack,id,entry,kind in re.findall(pattern, inc)]
assert len(rows) == 270
rows += [("face","face-feminine","Face Model/FaceModel V1.miobject","rig"),
         ("lapis","lapis-feminine","LapisFR v2.0.0/FEMININE/!!! IMPORT !!!.miobject","rig"),
         ("lapis","lapis-masculine","LapisFR v2.0.0/MASCULINE/!!! IMPORT !!!.miobject","rig"),
         ("ears","cat-ears","Cat ears/Cat Ears.miobject","rig")]
assert len({row[1] for row in rows}) == 274
types = Counter(row[3] for row in rows)
assert types == {"rig":4,"model":208,"object":29,"clip":33}
for pack,id,entry,kind in rows:
    data = json.loads(packs[pack].read(entry).decode("utf-8-sig"))
    if kind == "model":
        assert isinstance(data["parts"],list) and data["parts"], id
    elif kind == "clip":
        assert data["tempo"] > 0 and data["length"] >= 0 and data["keyframes"], id
    else:
        assert isinstance(data["timelines"],list) and data["timelines"], id
for z in packs.values(): z.close()
print("PASS: seven exact shipped ZIP checksums, safe members, 274 catalogue JSON assets, including 33 native clips")

def cross(a,b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def dot(a,b): return sum(x*y for x,y in zip(a,b))
def length(a): return math.sqrt(dot(a,a))
def normalize(a): return tuple(x/length(a) for x in a)
rng = random.Random(2027)
cases = [(0,0,1),(0,0,-1),(0,0,0),(1,0,0)] + [tuple(rng.uniform(-1,1) for _ in range(3)) for _ in range(10000)]
for a in cases:
    facing = normalize(a if length(a)>=.0001 else (0,1,0))
    right = cross((0,0,1),facing)
    if length(right)<.0001: right=cross((0,1,0),facing)
    right=normalize(right); up=cross(facing,right)
    assert abs(length(up)-1)<1e-9 and abs(dot(right,up))<1e-9
    assert dot(cross(right,up),facing)>.999999999
    for radius in (.01, .38, 4):
        quad = [tuple(radius*(sx*r+sy*u) for r,u in zip(right,up)) for sx,sy in ((-1,-1),(1,-1),(1,1),(-1,1))]
        for i in range(4):
            side = tuple(quad[i][j]-quad[(i+1)%4][j] for j in range(3))
            assert abs(length(side)-2*radius)<1e-8
snow=script("weather_state")
body=snow.split("function weather_snow_quad(",1)[1].split("// Fixed world cells",1)[0]
assert body.count("vbuffer_add_triangle_real(")==2
assert "weather_snow_quad(pos,radius,travel >= contact-0.081,angle)" in snow
assert "angle+pi/2)" not in snow
print("PASS: 10,004 camera bases (vertical and degenerate included); single square source integration")

for i in range(3):
    data=(ROOT / f"GmProject/datafiles/Data/Render/Brand{i}.png").read_bytes()
    assert data.startswith(b"\x89PNG\r\n\x1a\n") and data[25] == 6  # RGBA
    w,h=int.from_bytes(data[16:20],"big"),int.from_bytes(data[20:24],"big")
    for width,height in ((1920,1080),(3840,2160),(720,1280),(640,480),(64,64)):
        scale=min(width*.4/w,height*.034/h); pad=max(2,round(min(width,height)*.021))
        assert pad+w*scale<width and height-pad-h*scale>=0
export=script("export_update")
assert export.index("if (!render_samples_done)") < export.index("render_watermark_export(export_surface)")
assert export.index("render_watermark_export(export_surface)") < export.index("surface_save_lib(export_surface") < export.index("movie_frame(temp_file)")
assert "render_watermark = true" in script("action_toolbar_exportimage_save")
assert "render_watermark = true" in script("action_toolbar_exportmovie_save")
assert "popup_current.watermark = !popup_current.watermark" not in script("action_toolbar_export_watermark")
assert "render_watermark_image()" not in script("render_fx_overlay")
assert "surface_get_width(target)" in script("render_watermark_image")
assert "setting_watermark_" not in script("render_watermark_image")
print("PASS: RGBA branding assets, lower-left bounds, required completed-surface stamp before PNG/movie writes")
native=(ROOT/"CppProject/Gml/FileFunc.cpp").read_text()
assert "QMap<QString,QJsonObject> verifiedClips" in native and 'row.value("kind")=="clip"' in native
assert 'QString("mf-preset:")+id' in native
keyboard=script("app_update_keyboard")
assert 'string_pos("mf-preset:",fn)' in keyboard and 'character_preset_import(preset,save_id_get(tl_edit))' in keyboard
print("PASS: Animation Library and Character Studio share real verified preset clip IDs and strict native insertion")
print("Scope: real archive data, math and source regression only. Windows render and UI acceptance NOT RUN.")
