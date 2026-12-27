#!/usr/bin/env python3
"""Read-only preflight for editable MotionForge scene/object JSON, not a renderer.

Run on a native Save As copy (.miproject/.miobject). This deliberately does not
claim to parse .mimodel, .miframes, Prisma or Blockbench source dialects.
"""
import argparse
from decimal import Decimal, InvalidOperation
import json
import math
from pathlib import Path, PurePosixPath, PureWindowsPath
import re
import sys

LIMIT = 128 * 1024 * 1024
POSITION_PREFLIGHT_LIMIT = Decimal("1000000000")
TABLES = ("resources", "templates", "timelines", "markers")
RESERVED_IDS = {"", "root", "default", "minecraft", "null", "none"}
OPTIONAL_IDS = {None, "", "null"}
RESOURCE_SENTINELS = OPTIONAL_IDS | {"default", "minecraft", "none"}
RESOURCE_CHANNELS = {"TEXT_FONT", "SOUND_OBJ", "TEXTURE_OBJ", "TEXTURE_MATERIAL_OBJ",
                     "TEXTURE_NORMAL_OBJ"}
TRACK_CHANNELS = {"PATH_OBJ", "ATTRACTOR", "IK_TARGET", "IK_TARGET_ANGLE",
                  "LOOK_AT_TARGET", "ROT_TARGET", "POS_TARGET", "SCALE_TARGET"}
RESOURCE_KEYS = {"model_tex", "model_tex_material", "model_tex_normal",
                 "block_tex", "block_tex_material", "block_tex_normal", "text_font",
                 "tex", "tex_material", "tex_normal", "glint_tex"}
TIME_RE = re.compile(r"^[+]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?$")


def strict_pairs(items):
    value = {}
    for key, item in items:
        if key in value:
            raise ValueError(f"Duplicate JSON object key: {key!r}")
        value[key] = item
    return value


def no_constant(value):
    raise ValueError(f"Non-finite JSON number: {value}")


def time_number(value):
    """Decimal compare; reject duplicate numeric spellings, NaN and negatives."""
    if isinstance(value, bool) or not isinstance(value, (str, int, float)):
        raise ValueError("Expected numeric timeline position")
    raw = str(value)
    if len(raw) > 64 or not TIME_RE.fullmatch(raw):
        raise ValueError(f"Invalid numeric timeline position: {raw[:80]}")
    try:
        number = Decimal(raw)
    except InvalidOperation as exc:
        raise ValueError("Invalid decimal position") from exc
    if not number.is_finite() or number < 0:
        raise ValueError("Position must be finite and nonnegative")
    if number > POSITION_PREFLIGHT_LIMIT:
        raise ValueError("Position exceeds the structural preflight safety limit (1e9)")
    return number


def finite_number(value):
    return (isinstance(value, int) and not isinstance(value, bool)) or (isinstance(value, float) and math.isfinite(value))


def id_key(value):
    """Legacy numeric IDs can exist; do not coerce string '12' into numeric 12."""
    if isinstance(value, bool):
        return None
    if isinstance(value, str):
        return ("string", value) if value not in RESERVED_IDS else None
    if isinstance(value, int) and value >= 0:
        return ("legacy-int", value)
    return None


def is_sentinel(value, sentinels):
    if value is None or isinstance(value, str):
        return value in sentinels
    # A negative integer is a native technical reference; its exact meaning
    # depends on field/version. Track parent and shot references are stricter.
    return isinstance(value, int) and not isinstance(value, bool) and value < 0


MAX_AUTHORED_SHAPES = 32
WORLD_ROLES = re.compile(
    r"\b(terrain|ground|floor|road|path|pathway|map|tile|brick|block|soil|mountain|stone|dirt|sand|wood|furniture|house|building|wall|roof|village|"
    r"tree|forest|leaves|foliage|grass|fence|water|river|lake|ocean|lava|fire|"
    r"flame|campfire|landscape|scenery|world|themap|yer|uy|devor|tom|daraxt|suv|olov|qishloq)\b",
    re.IGNORECASE,
)

def authored_world_errors(tracks, templates, parents):
    """Fail closed for recognizable primitive environment objects; require manual intent review."""
    issues = []
    shape_keys = []
    for key, row in tracks.items():
        template = templates.get(id_key(row.get("temp")), {})
        if row.get("type") != "shape" and template.get("type") != "shape":
            continue
        shape_keys.append(key)
        names, seen, current = [], set(), key
        while current in tracks and current not in seen:
            seen.add(current)
            term = str(tracks[current].get("name", ""))
            # Names like OakTree and World_01 must be recognizable too.
            names.append(re.sub(r"([a-z])([A-Z])", r"\1 \2", term).replace("_", " ").replace("-", " "))
            current = parents.get(current)
        names.append(re.sub(r"([a-z])([A-Z])", r"\1 \2", str(template.get("name", ""))).replace("_", " ").replace("-", " "))
        if any(WORLD_ROLES.search(n) for n in names):
            issues.append(f"Authoring policy: primitive Shape {row.get('id')!r} in Minecraft world/environment role ({' / '.join(names)}); use a native Block/Scenery/model.")
    if len(shape_keys) > MAX_AUTHORED_SHAPES:
        issues.append(f"Authoring policy: {len(shape_keys)} standalone primitive Shapes exceed the {MAX_AUTHORED_SHAPES} scene limit; use native scenery, block repeat or existing catalog models.")
    return issues, len(shape_keys)


def validate(path, portable=False, authoring_policy=False):
    errors, warnings = [], []
    counts = {table: 0 for table in TABLES}
    counts["keyframes"] = 0
    def err(message):
        errors.append(message)
    def warn(message):
        warnings.append(message)
    path = Path(path)
    if path.suffix.lower() not in {".miproject", ".miobject"}:
        return ["Only native .miproject and .miobject JSON are supported."], warnings, counts
    try:
        if path.stat().st_size > LIMIT:
            raise ValueError("File exceeds 128 MiB read-only preflight limit")
        data = json.loads(path.read_text(encoding="utf-8-sig"),
                          object_pairs_hook=strict_pairs, parse_constant=no_constant)
    except (OSError, UnicodeError, ValueError, RecursionError) as exc:
        return [f"Read/JSON error: {exc}"], warnings, counts
    if not isinstance(data, dict):
        return ["Native JSON root must be an object"], warnings, counts

    # json.loads can also create inf from huge numeric exponents.
    stack = [("$", data)]
    while stack:
        label, value = stack.pop()
        if isinstance(value, float) and not math.isfinite(value):
            err(f"{label}: non-finite numeric value")
        elif isinstance(value, dict):
            stack.extend((f"{label}.{k}", v) for k, v in value.items())
        elif isinstance(value, list):
            stack.extend((f"{label}[{i}]", v) for i, v in enumerate(value))

    fmt = data.get("format")
    if not finite_number(fmt) or fmt <= 0 or int(fmt) != fmt:
        err("Missing or invalid positive format integer; target app must validate actual version")
    if not isinstance(data.get("created_in"), str):
        warn("created_in is missing; verify the source dialect with the target app")
    if path.suffix.lower() == ".miproject":
        project = data.get("project")
        if not isinstance(project, dict):
            err(".miproject missing project object")
        else:
            for name in ("tempo", "video_width", "video_height"):
                value = project.get(name)
                if not finite_number(value) or value <= 0:
                    err(f"project.{name}: expected positive number")
                elif name != "tempo" and int(value) != value:
                    err(f"project.{name}: expected integer pixels")
    indexed = {table: {} for table in TABLES}
    owners = {}
    for table in TABLES:
        records = data.get(table, [] if table == "markers" else None)
        if not isinstance(records, list):
            err(f"{table}: expected an array")
            continue
        counts[table] = len(records)
        for i, row in enumerate(records):
            label = f"{table}[{i}]"
            if not isinstance(row, dict):
                err(f"{label}: expected an object")
                continue
            key = id_key(row.get("id"))
            if key is None:
                err(f"{label}: invalid/reserved ID {row.get('id')!r}")
                continue
            if key in owners:
                err(f"{label}: duplicate ID {row['id']!r}, previously in {owners[key]}")
                continue
            owners[key] = label
            indexed[table][key] = row
    resources, templates, tracks = (indexed[k] for k in TABLES[:3])

    def reference(value, table, label, optional=None, technical=False):
        if optional is None:
            optional = OPTIONAL_IDS
        if value is None or isinstance(value, str):
            if value in optional:
                return None
        elif technical and is_sentinel(value, optional):
            return None
        key = id_key(value)
        if key is None or key not in table:
            err(f"{label}: unresolved reference {value!r}")
            return None
        return key

    def number(raw, label):
        try:
            return time_number(raw)
        except ValueError as exc:
            err(f"{label}: {exc}")
            return None

    def resource_ref(value, label):
        reference(value, resources, label, RESOURCE_SENTINELS, technical=True)

    def values(obj, label):
        if not isinstance(obj, dict):
            err(f"{label}: expected a value map")
            return
        for field, value in obj.items():
            if field in RESOURCE_CHANNELS:
                resource_ref(value, f"{label}.{field}")
            if field in TRACK_CHANNELS:
                reference(value, tracks, f"{label}.{field}", OPTIONAL_IDS, technical=True)

    for table_name in ("templates", "timelines"):
        for key, row in indexed[table_name].items():
            label = f"{table_name}/{row['id']}"
            for field in RESOURCE_KEYS:
                if field in row:
                    resource_ref(row[field], f"{label}.{field}")
            for field in ("item", "block"):
                if isinstance(row.get(field), dict):
                    for name in ("tex", "tex_material", "tex_normal"):
                        if name in row[field]:
                            resource_ref(row[field][name], f"{label}.{field}.{name}")

    for section, names in {
        "project": ("pack", "pack_material", "pack_normal"),
        "environment": ("image", "sky_sun_tex", "sky_moon_tex", "sky_clouds_tex",
                        "ground_tex", "ground_tex_material", "ground_tex_normal"),
    }.items():
        group = data.get(section)
        if isinstance(group, dict):
            for name in names:
                if name in group:
                    resource_ref(group[name], f"{section}.{name}")

    parent_map = {}
    for key, row in tracks.items():
        label = f"timelines/{row['id']} ({row.get('name', '')})"
        parent = row.get("parent")
        if parent == "root":
            parent_map[key] = None
        else:
            parent_key = reference(parent, tracks, f"{label}.parent", set())
            parent_map[key] = parent_key
        if row.get("has_temp") is True and is_sentinel(row.get("temp"), OPTIONAL_IDS):
            err(f"{label}: has_temp=true but no template ID")
        if "temp" in row:
            reference(row["temp"], templates, f"{label}.temp")
        for field in ("part_of", "part_root"):
            if field in row:
                reference(row[field], tracks, f"{label}.{field}")
        if "parts" in row:
            if not isinstance(row["parts"], list):
                err(f"{label}.parts must be an array")
            else:
                for i, part in enumerate(row["parts"]):
                    reference(part, tracks, f"{label}.parts[{i}]", set())
        for field in ("default_values", "current_values"):
            if field in row:
                values(row[field], f"{label}.{field}")
        frames = row.get("keyframes", {})
        if not isinstance(frames, dict):
            err(f"{label}.keyframes must be an object")
            continue
        counts["keyframes"] += len(frames)
        seen = set()
        for position, state in frames.items():
            point = number(position, f"{label}.keyframes")
            if point is not None:
                if point in seen:
                    err(f"{label}: duplicate numeric key position {position!r}")
                seen.add(point)
            values(state, f"{label}.keyframes[{position}]")

    done = set()
    for start in parent_map:
        chain = set()
        current = start
        while current is not None and current not in done:
            if current in chain:
                err(f"Parent cycle at timeline ID {current[1]!r}")
                break
            chain.add(current)
            current = parent_map.get(current)
        done.update(chain)

    shots = []
    for row in indexed["markers"].values():
        label = f"markers/{row['id']}"
        start = number(row.get("position"), f"{label}.position")
        if "motionforge_shot_camera" in row or "motionforge_shot_length" in row:
            camera = reference(row.get("motionforge_shot_camera"), tracks, f"{label}.camera", set())
            if camera is not None and tracks[camera].get("type") != "camera":
                err(f"{label}: shot target is not a camera")
            length = number(row.get("motionforge_shot_length"), f"{label}.length")
            if length is not None and length <= 0:
                err(f"{label}: shot length must be positive")
            if start is not None and length is not None and length > 0:
                shots.append((start, start + length, label))
    shots.sort()
    furthest = None
    for start, end, label in shots:
        if furthest is not None and start < furthest[0]:
            err(f"{label}: overlaps {furthest[1]}")
        if furthest is None or end > furthest[0]:
            furthest = (end, label)

    # World-relative files and pack directories may require app-specific export.
    # Enforce strict portable local paths only when requested, but report them
    # even in structure-only mode. Do not follow symlinks outside project.
    root = path.resolve().parent
    for row in resources.values():
        label = f"resources/{row['id']} ({row.get('type', '')})"
        name = row.get("filename")
        issue = err if portable else warn
        if not isinstance(name, str) or not name.strip():
            issue(f"{label}: no portable filename; verify native built-in/external resource")
            continue
        windows = PureWindowsPath(name)
        normalized = PurePosixPath(name.replace("\\", "/"))
        if windows.drive or windows.root or normalized.is_absolute() or ".." in normalized.parts or "\x00" in name or ":" in name:
            issue(f"{label}: nonportable/unsafe path {name!r}; use native Save As/relink")
            continue
        try:
            target = root.joinpath(*normalized.parts).resolve()
            if not target.is_relative_to(root):
                issue(f"{label}: resource escapes project folder {name!r}")
            elif row.get("type") in {"pack_unzipped", "from_world"}:
                if not target.exists():
                    issue(f"{label}: missing path {name!r}")
                else:
                    warn(f"{label}: verify nested pack/world dependencies in MotionForge")
            elif not target.is_file():
                issue(f"{label}: missing local resource {name!r}")
            elif target.stat().st_size == 0:
                issue(f"{label}: empty resource {name!r}")
        except (OSError, RuntimeError, ValueError) as exc:
            issue(f"{label}: cannot resolve {name!r}: {exc}")
    if authoring_policy:
        issues, count = authored_world_errors(tracks, templates, parent_map)
        counts["authored_shapes"] = count
        errors.extend(issues)
    return errors, warnings, counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", type=Path)
    parser.add_argument("--portable", action="store_true", help="Require local safe nonempty resource files")
    parser.add_argument("--authoring-policy", action="store_true", help="Enforce strict native Minecraft world policy for newly authored scenes")
    args = parser.parse_args()
    errors, warnings, counts = validate(args.project, args.portable, args.authoring_policy)
    for message in warnings:
        print(f"WARN: {message}")
    for message in errors:
        print(f"FAIL: {message}", file=sys.stderr)
    print("Counts:", ", ".join(f"{name}={value}" for name, value in counts.items()))
    print(f"Structural preflight: {'FAIL' if errors else 'PASS'} ({len(errors)} errors, {len(warnings)} warnings)")
    print("Scope: read-only JSON/selected reference/time/path checks; native opening, GPU, audio and render NOT RUN.")
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())

