#!/usr/bin/env python3
"""Exercise the production scalar GML helpers with a minimal C++ syntax adapter.

This is not an application build or a replacement for CppGen/GPU validation.
The adapter supports only the scalar functions named below and fails closed on
new GML syntax; their formulas are read from the source, not copied into tests.
"""

from pathlib import Path
import os
import re
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "GmProject/scripts/weather_state/weather_state.gml"
GEOMETRY = ROOT / "GmProject/scripts/render_weather/render_weather.gml"
FUNCTIONS = (
    "weather_number",
    "weather_hash",
    "weather_particle_amount",
    "weather_wind_time",
    "weather_wind_strength",
    "weather_wind_shear",
    "weather_flash",
    "weather_snow_cover",
    "weather_impact_age",
)
GEOMETRY_FUNCTIONS = ("weather_add_segment", "weather_add_hail", "weather_add_splash", "weather_add_settled_snow")


def scalar_function(source: str, name: str, result_type: str = "double") -> str:
    match = re.search(r"\bfunction " + re.escape(name) + r"\(([^)]*)\)\s*\{", source)
    if not match:
        raise AssertionError(f"Missing production helper: {name}")
    cursor = match.end()
    level = 1
    while level and cursor < len(source):
        level += (source[cursor] == "{") - (source[cursor] == "}")
        cursor += 1
    if level:
        raise AssertionError(f"Unbalanced production helper: {name}")
    body = source[match.end():cursor - 1]
    # Reject unsupported constructs instead of silently approximating them
    if re.search(r"\b(with|repeat|switch|globalvar|mod|div)\b|[\[\]@?]|\.[A-Za-z]", body):
        raise AssertionError(f"Scalar adapter needs explicit support for {name}")
    lines = []
    for line in body.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith("//"):
            lines.append(line)
            continue
        line = re.sub(r"\bvar\b", "double", line)
        if not stripped.startswith(("if ", "for ")) and stripped not in ("{", "}") and not stripped.endswith(";"):
            line += ";"
        lines.append(line)
    args = ", ".join("double " + arg.strip() for arg in match.group(1).split(","))
    return f"{result_type} {name}({args}) {{\n" + "\n".join(lines) + "\n}\n"


SUPPORT = r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>
constexpr double pi = 3.14159265358979323846;
double max(double a, double b) { return std::max(a, b); }
double min(double a, double b) { return std::min(a, b); }
double clamp(double x, double a, double b) { return std::clamp(x, a, b); }
double mod_fix(double x, double n) { return std::fmod(std::fmod(x, n) + n, n); }
bool is_real(double) { return true; }
using std::abs;
using std::cos;
using std::floor;
using std::round;
using std::sin;
double block_size = 16;
double lengthdir_x(double len, double dir) { return len * cos(pi * dir / 180); }
double lengthdir_y(double len, double dir) { return -len * sin(pi * dir / 180); }
struct Point { double x, y, z; };
struct Triangle { Point a, b, c; };
std::vector<Triangle> triangles;
void vbuffer_add_triangle_real(double ax, double ay, double az, double bx, double by, double bz,
                              double cx, double cy, double cz, double, double, double, double, double, double) {
    triangles.push_back({{ax,ay,az}, {bx,by,bz}, {cx,cy,cz}});
}
Point sub(Point a, Point b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
Point cross(Point a, Point b) { return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
double dot(Point a, Point b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
"""

CHECKS = r"""
int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    assert(weather_number(nan, 0.5, 0, 1) == 0.5);
    assert(weather_number(inf, 0.5, 0, 1) == 0.5);
    assert(weather_number(-inf, 0.5, 0, 1) == 0.5);
    assert(weather_number(-10, 0.5, 0, 1) == 0);
    assert(weather_number(10, 0.5, 0, 1) == 1);
    assert(weather_particle_amount(0, 1) * 75 == 300);
    assert(weather_particle_amount(1, 1) * 75 == 600);
    assert(weather_particle_amount(2, 1) * 75 == 900);
    assert(weather_particle_amount(2, 0) == 0);
    assert(weather_particle_amount(inf, nan) * 75 == 600);
    assert(abs(weather_snow_cover(0.2, 0.5, 10, 70) - 0.7) < 1e-12);
    assert(weather_snow_cover(0.2, 0.5, 10, 5) == 0.2);
    assert(weather_snow_cover(0.2, 0, 10, 10000) == 0.2);
    assert(weather_snow_cover(0.2, 1, 0, 10000) == 1);
    for (int frame = 1000; frame >= 0; --frame) {
        const double t = frame / 24.0;
        const double cover = weather_snow_cover(0.1, 0.5, 5, t);
        assert(cover >= 0.1 && cover <= 1);
        assert(cover == weather_snow_cover(0.1, 0.5, 5, t));
        const double age = weather_impact_age(t, 17, 0.75, 3);
        assert(age >= 0 && age < 3.75);
    }
    for (int d = -20; d < 40; ++d) {
        for (int i = -20; i < 40; ++i) {
            double particles = std::ceil(weather_particle_amount(d / 10.0, i / 10.0)) * 75;
            assert(particles >= 0 && particles <= 900);
        }
    }

    assert(weather_hash(0) * 2147483647.0 == 48272.0);
    for (int seed = -200; seed < 200; ++seed) {
        const double h = weather_hash(seed);
        assert(h >= 0 && h < 1);
        assert(h == weather_hash(seed + 2147483647.0));
        assert(h == weather_hash(seed));
    }

    // Wind speeds up with height, but stays bounded even below terrain.
    assert(abs(weather_wind_shear(-1000, 0, 64) - 0.65) < 1e-12);
    assert(abs(weather_wind_shear(0, 0, 64) - 0.65) < 1e-12);
    assert(abs(weather_wind_shear(192, 0, 64) - 0.975) < 1e-12);
    assert(abs(weather_wind_shear(384, 0, 64) - 1.30) < 1e-12);
    assert(abs(weather_wind_shear(1000000, 0, 64) - 1.30) < 1e-12);

    // Compare the analytic displacement to numerical integration of velocity
    for (double speed : {0.0, 0.1, 0.8, 2.7}) {
        for (double gust : {0.0, 0.2, 1.0, 3.0}) {
            assert(weather_wind_time(0, speed, gust, 23) == 0);
            if (gust == 0)
                assert(weather_wind_time(17.3, speed, gust, 23) == 17.3);
            constexpr int steps = 20000;
            constexpr double duration = 7.3;
            const double dt = duration / steps;
            double integral = 0;
            for (int j = 0; j <= steps; ++j) {
                const double t = j * dt;
                const double v = weather_wind_strength(t, speed, gust, 23);
                assert(v >= 1 && v <= 1 + gust);
                integral += (j == 0 || j == steps ? 0.5 : 1.0) * v * dt;
            }
            assert(abs(integral - weather_wind_time(duration, speed, gust, 23)) < 0.00002);
        }
    }

    // Exporting, reverse scrubbing and random seeks must sample the same events
    for (double interval : {2.0, 8.0, 120.0}) {
        for (double seed : {0.0, 17.0, 65535.0}) {
            assert(weather_flash(0, interval, seed) == 0);
            assert(weather_flash(interval - 0.001, interval, seed) == 0);
            bool found = false;
            std::vector<double> forward;
            const int samples = static_cast<int>(interval * 1000) + 1;
            for (int j = 0; j < samples; ++j) {
                const double t = j / 1000.0;
                const double flash = weather_flash(t, interval, seed);
                assert(flash >= 0 && flash <= 1);
                if (flash > 0) {
                    found = true;
                    assert(t >= interval * 0.25 && t <= interval * 0.75 + 0.32);
                }
                forward.push_back(flash);
            }
            assert(found);
            for (int j = samples - 1; j >= 0; --j)
                assert(forward[static_cast<std::size_t>(j)] == weather_flash(j / 1000.0, interval, seed));
        }
    }
    // The volume must have outward normals; zero-area and inverted hail faces break lighting
    weather_add_hail(0, 0, 0, 1);
    assert(triangles.size() == 8);
    for (const auto& t : triangles) {
        const Point normal = cross(sub(t.b,t.a),sub(t.c,t.a));
        assert(dot(normal,t.a) > 0);
        assert(dot(normal,normal) > 0);
        for (const Point p : {t.a,t.b,t.c})
            assert(abs(abs(p.x)+abs(p.y)+abs(p.z)-1) < 1e-12);
    }
    triangles.clear();
    weather_add_splash(0, 0, 0.1, 0.5, 1);
    assert(triangles.size() == 12);
    for (const auto& t : triangles) {
        assert(cross(sub(t.b,t.a),sub(t.c,t.a)).z > 0);
        assert(t.a.z == 0.1 && t.b.z == 0.1 && t.c.z == 0.1);
    }
    triangles.clear();
    weather_add_segment(0,0,0, 1,2,3, 0.1);
    assert(triangles.size() == 4);
    for (const auto& t : triangles) {
        const Point n = cross(sub(t.b,t.a),sub(t.c,t.a));
        assert(dot(n,n) > 0);
    }
    triangles.clear();
    weather_add_settled_snow(0, 0, 2.5, 0, 1);
    assert(triangles.size() == 2);
    const double landingRadius = abs(triangles.front().a.x);
    for (const auto& t : triangles) {
        assert(cross(sub(t.b,t.a),sub(t.c,t.a)).z > 0);
        assert(t.a.z == 2.5 && t.b.z == 2.5 && t.c.z == 2.5);
    }
    triangles.clear();
    weather_add_settled_snow(0, 0, 2.5, 0.75, 1);
    assert(abs(triangles.front().a.x) < landingRadius);
    std::cout << "Weather checks passed: bounds, budget, gust integral, snow buildup, landing geometry and frame-order independence\n";
}
"""


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    helpers = "\n".join(scalar_function(source, name) for name in FUNCTIONS)
    helpers += "\n".join(scalar_function(GEOMETRY.read_text(encoding="utf-8"), name, "void")
                          for name in GEOMETRY_FUNCTIONS)
    with tempfile.TemporaryDirectory(prefix="motionforge-weather-") as tmp:
        cpp = Path(tmp) / "weather.cpp"
        binary = Path(tmp) / "test-weather"
        cpp.write_text(SUPPORT + helpers + CHECKS, encoding="utf-8")
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        str(cpp), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
