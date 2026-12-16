#!/usr/bin/env python3
"""CPU-execute the production scalar coating and verify render wiring; not GPU QA."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
read = lambda p: (root / p).read_text(encoding="utf-8")
shader = read("GmProject/shaders/common_material/common_material.fsh")
formula = re.search(r"float weatherSnowCoverage\([^)]*\)\s*\{[^}]*\}", shader).group()
cpp = r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
using std::clamp;
float clamp(float x, double lo, double hi){return std::clamp(x,float(lo),float(hi));}
float smoothstep(double lo,double hi,float x){float t=clamp((x-lo)/(hi-lo),0.,1.);return t*t*(3.-2.*t);}
float mix(double a,double b,float t){return a+(b-a)*t;}
""" + formula + r"""
int main(){
 for(float grain:{0.f,.25f,.5f,.75f,1.f}){
   assert(weatherSnowCoverage(1,grain,0)==0);
   assert(weatherSnowCoverage(1,grain,1)>.999);
   assert(weatherSnowCoverage(0,grain,1)==0);
   assert(weatherSnowCoverage(-1,grain,1)==0);
   assert(weatherSnowCoverage(.5,grain,1)>0 && weatherSnowCoverage(.5,grain,1)<1);
   float prev=0;
   for(int i=0;i<=100;++i){float now=weatherSnowCoverage(1,grain,i/100.f);assert(now>=prev-1e-6);prev=now;}
 }
 std::cout<<"Production snow-coverage scalar checks passed\n";
}
"""
with tempfile.TemporaryDirectory() as folder:
    source = Path(folder) / "snow.cpp"
    binary = Path(folder) / "snow"
    source.write_text(cpp)
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
enum = read("GmProject/scripts/enums/enums.gml")
names = read("GmProject/scripts/shader_startup_uniforms/shader_startup_uniforms.gml")
assert re.search(r"ZOOM_AMOUNT,\s*WEATHER_SNOW,\s*amount", enum)
assert re.search(r'"uZoomAmount",\s*"uWeatherSnow"', names)
for base in ["common_gbuffers", "shader_color_fog", "shader_color_fog_lights", "shader_high_auxiliary", "shader_high_auxiliary_standard"]:
    fsh = read(f"GmProject/shaders/{base}/{base}.fsh")
    assert "common_material.WEATHER_SNOW_LIB" in fsh and "weatherSnowMask(" in fsh
    if base != "common_gbuffers":
        vsh = read(f"GmProject/shaders/{base}/{base}.vsh")
        normal = "vNormal" if base == "shader_color_fog_lights" else "vNormalWorld"
        assert f"varying vec3 {normal};" in fsh and f"varying vec3 {normal};" in vsh
for script in ["shader_use","render_world_tl_reset","render_world"]:
    assert "render_set_uniform(e_uniform.WEATHER_SNOW, 0)" in read(f"GmProject/scripts/{script}/{script}.gml")
assert "weather_ground_snow() : 0" in read("GmProject/scripts/render_world_tl/render_world_tl.gml")
assert "uIsWater > 0" in shader and "normalWorld.z" in shader
print("Snow shader integration contracts passed (not GPU compilation)")

d3d = read("CppProject/Asset/ShaderLoadD3D11.cpp")
assert "return LoadReleaseStageD3D11(code, target, dst, useCache)" in d3d
assert "hash.addData(code.toUtf8())" in d3d and "hash.addData(target.toUtf8())" in d3d
assert "QSaveFile file(cacheName)" in d3d
assert "D3DCompile(codeStd.c_str(), codeStd.size()" in d3d
assert 'LoadReleaseStageD3D11(code, "gs_4_0", data, useCache)' in read("CppProject/Asset/ShaderLoadPointD3D11.cpp")
print("DX11 shader-cache source contracts passed (not Windows runtime)")
