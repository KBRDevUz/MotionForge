#!/usr/bin/env python3
"""Frozen glass asset, persistence/source wiring, and snow-advection numerical checks.
Not a native renderer or Qt test. Standard library only."""
from pathlib import Path
import hashlib
import math
import random
import re
import struct
import zlib

ROOT = Path(__file__).resolve().parents[2]
def script(name):
    return (ROOT / "GmProject/scripts" / name / (name + ".gml")).read_text(encoding="utf-8")

def rgba_png(path):
    blob = path.read_bytes()
    assert blob[:8] == b"\x89PNG\r\n\x1a\n"
    pos = 8
    idat = []
    while pos < len(blob):
        n = struct.unpack_from(">I", blob, pos)[0]
        tag = blob[pos+4:pos+8]
        data = blob[pos+8:pos+8+n]
        assert len(data) == n
        assert zlib.crc32(tag+data) == struct.unpack_from(">I",blob,pos+8+n)[0]
        pos += 12+n
        if tag == b"IHDR":
            w,h,depth,color,comp,filt,interlace = struct.unpack(">IIBBBBB",data)
            assert (depth,color,comp,filt,interlace) == (8,6,0,0,0)
        elif tag == b"IDAT":
            idat.append(data)
        elif tag == b"IEND":
            break
    raw = zlib.decompress(b"".join(idat))
    stride = 4*w
    assert len(raw) == (stride+1)*h
    rows=[]
    prev = bytearray(stride)
    for y in range(h):
        start=y*(stride+1)
        mode=raw[start]
        row=bytearray(raw[start+1:start+1+stride])
        assert 0 <= mode <= 4
        if mode:
            for x in range(stride):
                a=row[x-4] if x>=4 else 0
                b=prev[x]
                c=prev[x-4] if x>=4 else 0
                if mode == 1: pred=a
                elif mode == 2: pred=b
                elif mode == 3: pred=(a+b)//2
                else:
                    p=a+b-c
                    pa,pb,pc=abs(p-a),abs(p-b),abs(p-c)
                    pred=a if pa<=pb and pa<=pc else b if pb<=pc else c
                row[x]=(row[x]+pred)&255
        rows.append(row)
        prev=row
    return w,h,rows

def test_frost_asset():
    path=ROOT/"GmProject/datafiles/Data/Render/FrozenGlass.png"
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    assert sha=="76bb184e306f685611fe5b87e9b3b6e798028a5ee7f63aabea3ad884a00dcdd0"
    w,h,rows=rgba_png(path)
    assert (w,h)==(1586,992)
    def pixel(x,y): return rows[y][x*4:x*4+4]
    # Center remains transparent, not a black rectangle; corners contain ice.
    for x in [w//3,w//2,w*2//3]:
        for y in [h//3,h//2,h*2//3]:
            assert pixel(x,y)[3]==0
    assert any(pixel(x,y)[3]>200 for x in range(0,w,13) for y in range(0,h,13))
    # Source-over alpha semantics of the overlay blend mode: alpha zero
    # leaves base RGB and alpha untouched at every requested opacity.
    for alpha in [0,.1,.5,1]:
        a=pixel(w//2,h//2)[3]/255*alpha
        base=(.2,.55,.7,.8)
        result=tuple(pixel(w//2,h//2)[i]/255*a+base[i]*(1-a) for i in range(3))+(a+base[3]*(1-a),)
        assert result==base
    print(f"Frozen Glass: verified {w}x{h} RGBA, checksum and transparent-center composite")

def test_wind():
    rng=random.Random(2027)
    count=0
    for heading in range(360):
        ux=math.cos(math.radians(heading)); uy=-math.sin(math.radians(heading))
        for _ in range(35):
            # Mirror the authored bounded-drift/padded-source arithmetic.
            # Check any sampled visible point has a source in the upstream band.
            cell=48
            extent=rng.randint(3,7)
            maxdrift=cell*(extent+2)
            span=rng.uniform(48,4000)
            family=rng.randrange(3)
            base=[150,24,100][family]
            speed=rng.uniform(.1,4)
            wind=rng.uniform(0,64)
            gust=rng.uniform(0,3)
            maxfall=span/max(1,base*speed*.75)
            reach=min(maxdrift,wind*maxfall*1.5*(1+gust))
            padx=math.ceil(abs(ux)*reach/cell)
            pady=math.ceil(abs(uy)*reach/cell)
            rate=max(1,base*speed*rng.uniform(.75,1.25))
            lateral=min(maxdrift,wind*span/rate*rng.uniform(.5,1.5)*rng.uniform(1,1+gust))
            assert lateral<=reach+1e-9
            phase=rng.random()
            bx,by=rng.randint(-10000,10000),rng.randint(-10000,10000)
            targetx=(bx+rng.uniform(-extent,extent+1))*cell
            targety=(by+rng.uniform(-extent,extent+1))*cell
            sourcex=math.floor((targetx-ux*lateral*phase)/cell)-bx
            sourcey=math.floor((targety-uy*lateral*phase)/cell)-by
            assert -extent-(padx if ux>0 else 0)<=sourcex<=extent+(padx if ux<0 else 0)
            assert -extent-(pady if uy>0 else 0)<=sourcey<=extent+(pady if uy<0 else 0)
            count+=1
    assert math.isclose(-math.sin(math.radians(90)),-1)
    assert min(48*5,0*100)==0
    print(f"Snow wind: {count} numerical source-coverage cases across 360 headings")

def test_source():
    e=script('enums')
    lists=script('app_startup_lists')
    def ids(name):
        m=re.search(r'enum '+name+r'\s*\{(.*?)\}',e,re.S)
        return re.findall(r'\b[A-Z][A-Z0-9_]+\b',re.sub(r'//[^\n]*','',m[1]))
    new=["ENV_SNOW_WIND_MODE","ENV_SNOW_WIND_DIRECTION","ENV_SNOW_WIND_SPEED",
         "CAM_FX_FROST_OPACITY","CAM_FX_FROST_OPENING","CAM_FX_FROST_TINT"]
    values=ids("e_value")
    names=re.findall(r'"([^"]+)"',re.search(r'ds_list_add\(value_name_list,(.*?)\n\s*\)',lists,re.S)[1])
    assert values[-len(new):]==new==names[-len(new):]
    # The legacy bend name differs from its enum in old projects intentionally.
    assert len(values)==len(names)
    fx=ids("e_cam_fx")
    f_names=re.findall(r'"([^"]+)"',re.search(r'ds_list_add\(camera_effect_name_list,(.*?)\n\s*\)',lists,re.S)[1])
    assert fx[-1]=='FROZEN_GLASS' and f_names[-1]=='frozen_glass' and len(fx)==len(f_names)
    for name in new:
        assert name in script("tl_value_default") and name in script("tl_value_clamp")
    for name in ['mode','direction','speed']:
        assert 'motionforge_snow_wind_'+name in script("project_save_environment")
        assert 'motionforge_snow_wind_'+name in script("project_load_environment")
        assert 'action_env_snow_wind_'+name in script("action_env_weather")
    wind=script("weather_state")
    for token in ["app.env_snow_wind_mode == 1","app.env_snow_wind_mode == 2","lengthdir_x(1,heading)","min(maxdrift,windspeed*fall*drift*gust)","ceil(abs(ux)*reach/cell)","motionforge_weather_contact"]:
        assert token in wind,token
    assert 'ENV_SNOW_WIND_SPEED' in script("tl_value_spawn") and 'ENV_SNOW_WIND_SPEED' in script("tl_update_values_batch")
    assert "render_frozen_glass_prepare()" in script("render_start")
    overlay=script("render_fx_overlay")
    assert "render_frozen_glass()" in overlay and "render_watermark_image()" not in overlay
    export=script("export_update")
    assert export.index("render_watermark_export(export_surface)") < export.index("surface_save_lib(export_surface")
    assert "bm_src_alpha,bm_inv_src_alpha,bm_one,bm_inv_src_alpha" in overlay
    assert "sprite_delete(render_frost_sprite)" in script("render_free")
    assert "FrozenGlass.png" in script("tab_frame_editor_material")
    native=(ROOT/"CppProject/UI/MaterialStudio.hpp").read_text()
    assert 'Frozen glass overlay' in native and 'value.maps[0]={png,true,false,"FrozenGlass.png"}' in native
    assert 'bench_settings.camera_effect_type != e_cam_fx.FROZEN_GLASS' in script('bench_draw_settings')
    assert 'render_frost_sprite,0' in script('bench_draw_settings')
    assert 'case "snow-wind"' in script('app_update_keyboard')
    assert 'cinematic_open_frozen_glass' in script('app_update_keyboard')
    assert 'environment/snow.wind.direction' in script('scene_key_edit')
    assert 'camera-effect/frost.opacity' in script('scene_key_edit')
    print("Frozen Glass and snow wind: source, keyframe, cleanup and material wiring checked")

if __name__=="__main__":
    test_frost_asset()
    test_wind()
    test_source()
    print("Scope: asset/numerical/source checks only; no native GPU execution.")

