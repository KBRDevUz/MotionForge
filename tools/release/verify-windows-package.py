#!/usr/bin/env python3
"""Validate the shipped PE architecture and its actual Win32 icon resources."""

import argparse
import hashlib
import json
from pathlib import Path
import struct
import zipfile


def require(condition, message):
    if not condition:
        raise ValueError(message)


class PeResources:
    def __init__(self, data):
        self.data = data
        require(data[:2] == b"MZ", "Executable has no DOS header")
        pe = self.unpack("<I", 0x3C)[0]
        require(data[pe:pe + 4] == b"PE\0\0", "Executable has no PE header")
        machine, sections = self.unpack("<HH", pe + 4)
        require(machine == 0x8664, "Executable is not Windows AMD64")
        optional_size = self.unpack("<H", pe + 20)[0]
        optional = pe + 24
        require(self.unpack("<H", optional)[0] == 0x20B, "Executable is not PE32+")
        require(optional_size >= 136, "PE optional header has no resource directory")
        self.resource_rva, resource_size = self.unpack("<II", optional + 128)
        require(self.resource_rva and resource_size, "Executable has no resources")
        self.sections = []
        for index in range(sections):
            row = optional + optional_size + index * 40
            virtual_size, virtual_address, raw_size, raw_address = self.unpack("<IIII", row + 8)
            self.sections.append((virtual_address, virtual_size, raw_address, raw_size))

    def unpack(self, pattern, offset):
        require(0 <= offset <= len(self.data) - struct.calcsize(pattern), "PE resource exceeds file bounds")
        return struct.unpack_from(pattern, self.data, offset)

    def offset(self, rva, size):
        for virtual_address, virtual_size, raw_address, raw_size in self.sections:
            delta = rva - virtual_address
            if 0 <= delta < max(virtual_size, raw_size):
                require(delta + size <= raw_size, "PE resource extends into virtual padding")
                require(raw_address + delta + size <= len(self.data), "PE resource is truncated")
                return raw_address + delta
        raise ValueError("PE resource points outside mapped sections")

    def directory(self, relative):
        base = self.offset(self.resource_rva + relative, 16)
        named, numbered = self.unpack("<HH", base + 12)
        require(named + numbered <= 4096, "Unbounded resource directory")
        for index in range(named + numbered):
            key, target = self.unpack("<II", self.offset(self.resource_rva + relative + 16 + index * 8, 8))
            # Numeric resource types/IDs are used for icons; named group IDs are
            # accepted as opaque IDs because the matching icon payload proves identity.
            yield key, bool(target & 0x80000000), target & 0x7FFFFFFF

    def resources(self, kind):
        result = {}
        for type_id, type_directory, type_target in self.directory(0):
            if type_id != kind:
                continue
            require(type_directory, "Resource type has no directory")
            for resource_id, resource_directory, resource_target in self.directory(type_target):
                require(resource_directory, "Resource has no language directory")
                payloads = []
                for _language, nested, target in self.directory(resource_target):
                    require(not nested, "Unexpected nested language resource")
                    address, length, _codepage, _reserved = self.unpack("<IIII", self.offset(self.resource_rva + target, 16))
                    start = self.offset(address, length)
                    payloads.append(self.data[start:start + length])
                result[resource_id] = payloads
        return result


def ico_frames(path):
    data = path.read_bytes()
    reserved, kind, count = struct.unpack_from("<HHH", data)
    require(reserved == 0 and kind == 1 and 1 <= count <= 64, "Invalid source ICO")
    frames = {}
    for index in range(count):
        width, height, _colors, _reserved, planes, bits, length, offset = struct.unpack_from("<BBBBHHII", data, 6 + index * 16)
        size = (width or 256, height or 256)
        require(size not in frames, "Duplicate source ICO dimensions")
        require(planes == 1 and bits == 32, "Expected 32-bit source icon")
        require(offset + length <= len(data), "Truncated source ICO")
        frames[size] = data[offset:offset + length]
    require((16, 16) in frames and (256, 256) in frames, "Source ICO lacks small/large frames")
    return frames


def verify_icon(pe, source):
    icons = pe.resources(3)
    for payloads in pe.resources(14).values():
        for group in payloads:
            require(len(group) >= 6, "Truncated group icon")
            reserved, kind, count = struct.unpack_from("<HHH", group)
            if reserved or kind != 1 or count != len(source):
                continue
            require(len(group) >= 6 + count * 14, "Truncated group icon frames")
            matched = set()
            for index in range(count):
                width, height, _colors, _reserved, _planes, _bits, length, resource_id = struct.unpack_from("<BBBBHHIH", group, 6 + index * 14)
                size = (width or 256, height or 256)
                expected = source.get(size)
                if expected is not None and length == len(expected) and expected in icons.get(resource_id, []):
                    matched.add(size)
            if matched == set(source):
                return sorted([list(size) for size in matched])
    raise ValueError("Win32 icon resources do not match the new MotionForge ICO")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--folder", required=True, type=Path)
    parser.add_argument("--icon", required=True, type=Path)
    parser.add_argument("--archive", type=Path)
    args = parser.parse_args()
    folder = args.folder
    required = ["MotionForge.exe", "vcomp140.dll", "Data/Languages/english.milanguage", "THIRD_PARTY_NOTICES.md", "LICENSES/Apache-2.0.txt", "LICENSES/TinyBVH-MIT.txt", "LICENSES/MD4C-MIT.md", "README.md", "VERSION", "build-info.json", "installation-manifest.json"]
    for name in required:
        path = folder / name
        require(path.is_file() and path.stat().st_size > 0, f"Missing package file: {name}")
    for name in ["Data", "Particles", "Schematics", "docs", "LICENSES"]:
        require((folder / name).is_dir(), f"Missing package directory: {name}")
    manifest = json.loads((folder / "installation-manifest.json").read_text(encoding="utf-8"))
    require(manifest.get("schema") == 1 and isinstance(manifest.get("files"), dict), "Invalid installed file manifest")
    actual_files = {path.relative_to(folder).as_posix(): path for path in folder.rglob("*") if path.is_file() and path != folder / "installation-manifest.json"}
    require(set(manifest["files"]) == set(actual_files), "Installed file manifest does not cover the package")
    for name, path in actual_files.items():
        require(hashlib.sha256(path.read_bytes()).hexdigest() == manifest["files"][name], f"Installed file hash mismatch: {name}")
    executable = (folder / "MotionForge.exe").read_bytes()
    require(len(executable) > 100_000, "Executable is implausibly small")
    dimensions = verify_icon(PeResources(executable), ico_frames(args.icon))
    report = {"architecture": "windows-x64", "executable_bytes": len(executable),
              "executable_sha256": hashlib.sha256(executable).hexdigest(), "embedded_icon_sizes": dimensions}
    if args.archive:
        with zipfile.ZipFile(args.archive) as archive:
            require(archive.testzip() is None, "ZIP CRC verification failed")
            names = archive.namelist()
            require(len(names) == len(set(names)), "ZIP contains duplicate paths")
            require(all(name.startswith("MotionForge/") and ".." not in name.split("/") and "\\" not in name for name in names), "ZIP has an unexpected root or unsafe path")
            for name in required:
                require("MotionForge/" + name in names, f"ZIP omits {name}")
            for name, expected in manifest["files"].items():
                require(hashlib.sha256(archive.read("MotionForge/" + name)).hexdigest() == expected, f"ZIP file differs from manifest: {name}")
            require(hashlib.sha256(archive.read("MotionForge/MotionForge.exe")).hexdigest() == report["executable_sha256"], "ZIP executable differs from verified build")
        report["archive_bytes"] = args.archive.stat().st_size
        report["archive_sha256"] = hashlib.sha256(args.archive.read_bytes()).hexdigest()
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
