#!/usr/bin/env python3
"""Check serialized channel compatibility, GameMaker resources and UI translations.

Works in a full checkout and the focused development snapshot. It inspects the
actual metadata used by loading/saving and resource compilation, not copies of
the implementation. The baseline hash pins the 264 pre-existing channel IDs at
upstream eb7510306afc1788da07e0d309dd7d7b7f27a52f.
"""

import hashlib
import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]
GM = ROOT / "GmProject"
BASELINE_COUNT = 264
BASELINE_HASH = "6189453c3b1dd66d779a2408b1f231f223ed4f062a7d5814923ae4a8bf39f95e"
BASELINE_NAMES_HASH = "f0bfceea6894347e49d3c7fbc0e8b98accb56be895607b8759ba48b328037cad"
FEATURE = re.compile(
    r"^(weather_state|tab_weather|action_camera_cinematic|camera_cinematic_.+|"
    r"tab_frame_editor_camera_cinematic|physics_.+|action_tl_physics_.+|tab_timeline_editor_physics|"
    r"interface_scale_get|window_fullscreen_get|window_fullscreen_set|action_setting_fullscreen|"
    r"asset_prepare_import|project_ensure_workspace|project_recovery_.+)$"
)


def read_script(name: str) -> str:
    return (GM / "scripts" / name / (name + ".gml")).read_text(encoding="utf-8")


def json_metadata(path: Path):
    """Allow GameMaker trailing commas while preserving quoted text verbatim."""
    source = path.read_text(encoding="utf-8-sig")
    output = []
    quoted = False
    escaped = False
    for index, char in enumerate(source):
        if quoted:
            output.append(char)
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == '"':
                quoted = False
            continue
        if char == '"':
            quoted = True
        if char == "," and source[index + 1:].lstrip().startswith(("}", "]")):
            continue
        output.append(char)
    return json.loads("".join(output))


def check_channels() -> int:
    enums = read_script("enums")
    match = re.search(r"\benum e_value\s*\{([^}]+)\}", enums)
    assert match, "Missing serialized value enum"
    body = re.sub(r"//[^\n]*", "", match.group(1))
    names = [name.strip() for name in body.split(",") if name.strip() != "amount" and name.strip()]
    assert all(re.fullmatch(r"[A-Z][A-Z_0-9]*", name) for name in names), "Review explicit enum ID changes"
    assert len(names) == len(set(names)), "Duplicate serialized value enum name"
    baseline = "\n".join(names[:BASELINE_COUNT]) + "\n"
    assert hashlib.sha256(baseline.encode()).hexdigest() == BASELINE_HASH, "Existing channel IDs were reordered"

    lists = read_script("app_startup_lists")
    match = re.search(r"ds_list_add\(value_name_list,([\s\S]*?)\n\s*\)", lists)
    assert match, "Missing serialized value-name map"
    serialized = re.findall(r'"([A-Z][A-Z_0-9]*)"', match.group(1))
    # BEND_ANGLE_LEGACY deliberately serializes as BEND_ANGLE at old index 9
    previous_names = "\n".join(serialized[:BASELINE_COUNT]) + "\n"
    assert hashlib.sha256(previous_names.encode()).hexdigest() == BASELINE_NAMES_HASH, "Existing serialized names changed"
    assert len(serialized) == len(set(serialized)), "Duplicate serialized channel name"
    assert len(names) == len(serialized) and names[BASELINE_COUNT:] == serialized[BASELINE_COUNT:], "New enum indices and serialized names disagree"
    return len(names)


def feature_sources():
    return sorted(path for path in (GM / "scripts").glob("*/*.gml") if FEATURE.fullmatch(path.stem))


def check_resources(sources) -> int:
    project = json_metadata(GM / "Mine-imator.yyp")
    resources = [entry["id"] for entry in project["resources"]]
    paths = [entry["path"] for entry in resources]
    assert len(paths) == len(set(paths)), "Duplicate GameMaker resource paths"
    by_path = {entry["path"]: entry for entry in resources}
    assert sources, "No feature sources were inspected"
    for source in sources:
        metadata = source.with_suffix(".yy")
        assert metadata.exists(), f"Missing script metadata for {source.stem}"
        script = json_metadata(metadata)
        relative = metadata.relative_to(GM).as_posix()
        assert relative in by_path, f"Script omitted from project resources: {relative}"
        assert script["name"] == source.stem == by_path[relative]["name"], f"Resource identity mismatch: {relative}"
        assert script["resourceType"] == "GMScript", f"Wrong resource type: {relative}"
    return len(sources)


def flatten_language(source, prefix=""):
    result = {}
    for key, value in source.items():
        # Match language_load_map: keys containing '/' are namespace maps
        if "/" in key:
            if isinstance(value, dict):
                result.update(flatten_language(value, prefix + key))
        else:
            result[prefix + key] = value
    return result


def check_labels(sources) -> int:
    language = flatten_language(json_metadata(GM / "datafiles/Data/Languages/english.milanguage"))
    keys = set()
    # Include the existing panels receiving new controls as well as feature scripts
    extra = ["tab_frame_editor_camera", "tab_frame_editor_camera_effect_type", "tab_properties_environment",
             "tab_settings_interface", "tab_settings_program", "project_save", "list_init", "window_draw_load_assets"]
    texts = [(source.name, source.read_text(encoding="utf-8")) for source in sources]
    texts += [(name, read_script(name)) for name in extra]
    for name, source in texts:
        for match in re.finditer(r'"((?:environment/weather|camera/cinematic|physics/|recovery/|settings/interface_scale|settings/fullscreen|startup/loading_resources)[^"\n]*)"', source):
            if source[match.end():].lstrip().startswith("+"):
                continue  # A dynamic prefix is not a static translation key
            key = match.group(1)
            assert key in language and isinstance(language[key], str) and language[key], f"Missing UI text {key} in {name}"
            keys.add(key)
    assert keys, "No feature translation keys were inspected"
    return len(keys)


def check_native_bridges() -> int:
    spec = json_metadata(ROOT / "CppGen/gml.json")["functions"]
    bridges = {
        "motionforge_blockbench_convert": ("string", "CppProject/Gml/FileFunc.cpp", ["string", "real"],
                                           ["StringType", "RealType"], "CppProject/Blockbench/BlockbenchModel.cpp"),
        "motionforge_physics_bake": ("string", "CppProject/Function/Physics.cpp", ["string"],
                                    ["StringType"], "CppProject/Physics/PhysicsJson.cpp"),
        "motionforge_startup_file": ("string", "CppProject/Gml/LaunchFunc.cpp", [], [], "CppProject/Launch/OpenRequest.hpp"),
    }
    native_type = {"string": "StringType", "int": "IntType", "bool": "BoolType", "void": "void"}
    recovery = {
        "motionforge_project_write": ("bool", ["int", "int", "string"]),
        "motionforge_recovery_write": ("string", ["int", "int", "string", "string", "string", "int"]),
        "motionforge_recovery_last_error": ("string", []),
        "motionforge_recovery_is_snapshot": ("bool", ["string"]),
        "motionforge_recovery_source_directory": ("string", ["string"]),
        "motionforge_recovery_workspace": ("string", []),
        "motionforge_recovery_choose": ("string", ["bool"]),
        "motionforge_recovery_prepare_restore": ("string", ["string"]),
        "motionforge_recovery_clean_exit": ("void", []),
    }
    for name, (result, args) in recovery.items():
        bridges[name] = (result, "CppProject/Gml/RecoveryFunc.cpp", args,
                         [native_type[arg] for arg in args], "CppProject/Recovery/RecoveryStore.cpp")
    for name, (result, filename, args, native_types, module) in bridges.items():
        assert name in spec and spec[name]["return"] == result and spec[name]["args"] == args, f"Wrong CppGen signature: {name}"
        source = (ROOT / filename).read_text(encoding="utf-8")
        match = re.search(r"\b" + native_type[result] + r"\s+" + name + r"\s*\(([^)]*)\)\s*\{", source)
        assert match, f"Missing native implementation: {name}"
        actual = [arg.strip().split()[0] for arg in match.group(1).split(",") if arg.strip()]
        assert actual == native_types, f"Native and generated declaration disagree: {name}"
        assert (ROOT / module).is_file(), f"Missing bridge implementation module: {module}"
    # These modules are linked by the existing recursive CppProject source discovery
    cmake = (ROOT / "CppProject/CMakeLists.txt").read_text(encoding="utf-8")
    assert re.search(r"file\(GLOB_RECURSE PROJECT_SOURCES[^)]*\$\{CMAKE_CURRENT_SOURCE_DIR\}/\*\.cpp", cmake), "Review native source registration"
    assert re.search(r"add_executable\([^)]*\$\{PROJECT_SOURCES\}", cmake), "Native modules are not linked into the application"
    return len(bridges)


def main() -> None:
    channels = check_channels()
    sources = feature_sources()
    resources = check_resources(sources)
    labels = check_labels(sources)
    bridges = check_native_bridges()
    print(f"Integration checks passed: {BASELINE_COUNT} stable old IDs, {channels} mapped channels, "
          f"{resources} registered feature scripts, {labels} static UI labels, {bridges} native bridges")


if __name__ == "__main__":
    main()
