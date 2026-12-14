# Prisma3D native import: stage 1

The native C++ reader identifies two observed MessagePack project layouts (modern 0x14d38218 and legacy 0x25200000), .pobject mesh containers and .pclip animation documents. It records IDs, names, parent IDs, component names, raw transform data and source record byte spans. It does not convert the source coordinates or decode animation curves or skinning.

Import Asset accepts .prisma, .proj, .pobject, .pclip and legacy ZIP projects. The archive preflight reports file and record counts. Archive extraction is optional and uses a fresh user-selected output subdirectory with a JSON manifest. The original modified ZIP signature is fixed only in a temporary copy. Every original entry is copied byte-for-byte after validation, including video, audio, textures, fonts and unknown entries. Standalone documents cannot automatically resolve external assets.

Limits: 128 MiB per binary document, 16 GiB archive/expanded size, 20,000 ZIP entries, bounded MessagePack recursion and traversal, path validation. These limits deliberately fail closed, not silently discard assets.

Not implemented: Mine-imator scene insertion, mesh geometry/UV/material mapping, bone skinning, legacy and modern keyframe evaluation, camera/light mapping, video texture decoding/synchronization, round-trip saving. The diagnostic explicitly does not report a successful scene import. Private reference projects are not committed. Existing MI/MI SU import paths are retained.

Tests: `tools/prisma/test_document.cpp` and `tools/prisma/test_archive.cpp`. The workflow compiles the standalone reader and archive tests, not the complete application.
