# Third-party notices

## AgX and AgX Punchy tone mapping

The shader in `GmProject/shaders/common_tonemap_agx` is adapted from Google
Filament's `ToneMapper.cpp` implementation and has been modified for GLSL,
Mine-imator's linear Rec. 709 input, and Shady shader-library integration.

Copyright 2021 The Android Open Source Project. Licensed under the Apache
License, Version 2.0.

Source: https://github.com/google/filament/blob/main/filament/src/ToneMapper.cpp

## PBR Neutral tone mapping

The shader in `GmProject/shaders/common_tonemap_pbr_neutral` is adapted from
the Khronos PBR Neutral reference implementation and has been modified for
Mine-imator's naming, formatting, and Shady shader-library integration.

Copyright 2023 The Khronos Group Inc. Licensed under the Apache License,
Version 2.0.

Source: https://github.com/KhronosGroup/ToneMapping/blob/main/PBR_Neutral/pbrNeutral.glsl

The full Apache License 2.0 text is available at
`LICENSES/Apache-2.0.txt`.

---

## Additional provenance and component notices — 2026-12-15 audit

The preceding AgX and PBR Neutral notices are preserved verbatim. The following
sections add attribution and verified component information for MotionForge
snapshot `a7a51232f4ccf96685bc4919ec0d2d3f5c622585`. They do not change any
upstream license, establish a license for the complete application, or transfer
third-party copyright to MotionForge. This document is an attribution inventory;
it is not yet a verified, complete distributable license bundle. See
[LICENSE_AUDIT.md](LICENSE_AUDIT.md) for evidence, conditions and unresolved
permissions.

### Mine-imator and MI SU ancestry

MotionForge contains the Mine-imator-derived MI SU codebase and subsequent
integration changes. The import commit
[`b6469d759af248f35932bc05ea14ce417d4d16a6`](https://github.com/KBRDevUz/MotionForge/commit/b6469d759af248f35932bc05ea14ce417d4d16a6)
and the imported [MI SU commit](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build/commit/0cec786f56bc880461a6dca681d5da601c83bbb0)
share tree `7023a692c39c27aa293c66871ff75b1eeee26eef`.
Credit for inherited engine and application work remains with the original
[Mine-imator project](https://github.com/stuffbydavid/Mine-imator), its contributors,
and the contributors to [MI SU](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build).
MotionForge integration and feature work is a separate contribution.

The official historical Mine-imator [MIT license](https://github.com/stuffbydavid/Mine-imator/blob/d953fc8163e734a9e91cc43dd5ddb8d04c7de69a/LICENSE)
states **Copyright (c) 2018 David Norgren**. Its scope must be established for
specific inherited material; this historical file is not a verified blanket
grant for all later 2.x, MI SU, asset and contributor changes. The current
audited tree has no application-wide LICENSE. This attribution does not fill
that permission gap.

### Inherited GameMaker installer terms

The Windows GameMaker project retains two identical, unversioned end-user
agreements: [`options/windows/License.txt`](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/options/windows/License.txt)
and [`options/windows/installer/license.txt`](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/options/windows/installer/license.txt).
Both match the [inherited MI SU installer text](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build/blob/0cec786f56bc880461a6dca681d5da601c83bbb0/GmProject/options/windows/installer/license.txt),
Git blob `e24657f6f89ae53b21b308eef571855df18705ce`. The text identifies
**YoYo Games Ltd's rights in GameMaker** and permits conditional personal or
commercial application use while restricting redistribution, modification and
reverse engineering except as expressly permitted. It is not an established
source-code or modified-fork redistribution grant.

The [GameMaker Windows options](https://github.com/KBRDevUz/MotionForge/blob/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b/GmProject/options/windows/options_windows.yy)
select the installer copy. The inspected native CMake installation and portable
package rules do not select either file, and a GameMaker runtime was not
established as part of the native executable. Applicability/adoption for a
MotionForge deliverable is **UNVERIFIED**. This attribution does not adopt,
replace or remove the agreement, or substitute it for component licenses;
see [LICENSE_AUDIT.md](LICENSE_AUDIT.md) for the evidence and open questions.

### Additional tone-mapping sources

The following references are explicitly named in
`GmProject/shaders/common_color/common_color.fsh`. Exact adaptation revisions
and the completeness of downstream notice delivery remain under review.

| Adapted or referenced implementation | Attribution and primary license evidence |
| --- | --- |
| ACES fit | Stephen Hill, via TheRealMJP/BakingLab. The [reference file](https://github.com/TheRealMJP/BakingLab/blob/master/BakingLab/ACES.hlsl) also credits MJP and David Neubelt. [MIT LICENSE](https://github.com/TheRealMJP/BakingLab/blob/master/LICENSE): **Copyright (c) 2016 MJP**. |
| Uchimura / Gran Turismo | GLSL adaptation referencing [yaoling1997/GT-ToneMapping](https://github.com/yaoling1997/GT-ToneMapping). [MIT LICENSE](https://github.com/yaoling1997/GT-ToneMapping/blob/main/LICENSE): **Copyright (c) 2023 yaoling1997**. |
| Hable / Uncharted 2 | John Hable's curve, referenced through [tizian/tonemapper](https://github.com/tizian/tonemapper). [MIT LICENSE.txt](https://github.com/tizian/tonemapper/blob/master/LICENSE.txt): **Copyright (c) 2022 Tizian Zeltner**. |
| GT7 | [Filament's ToneMapper.cpp](https://github.com/google/filament/blob/main/filament/src/ToneMapper.cpp) contains a separate embedded MIT notice for the GT7 implementation: **Copyright (c) 2025 Polyphony Digital Inc.** The file refers to the SIGGRAPH 2025 work by Yasutomi, Suzuki and Uchimura. |

The applicable MIT permission and warranty notices must accompany copies or
substantial portions of the covered implementations. These attribution entries
and source links do not replace the full original notices. The embedded GT7 MIT
notice is distinct from Filament's Apache-2.0 file header.

For PBR Neutral, the original local notice above records 2023. The inspected
current Khronos [REUSE declaration](https://github.com/KhronosGroup/ToneMapping/blob/main/.reuse/dep5)
records **Copyright: 2024 The Khronos Group, Inc.** and **Apache-2.0** for
`PBR_Neutral/pbrNeutral.glsl`. The earlier notice has not been overwritten;
the exact adapted revision and its notices still need to be matched.

### Other rendering references

Source comments additionally acknowledge:

- Timothy Lottes's [SDR tone-mapping presentation](https://gpuopen.com/wp-content/uploads/2016/03/GdcVdrLottes.pdf).
- Joey de Vries's LearnOpenGL [PBR lighting](https://learnopengl.com/PBR/Lighting)
  and [specular IBL](https://learnopengl.com/PBR/IBL/Specular-IBL) material.
- Morgan McGuire and Michael Mara's
  [Efficient GPU Screen-Space Ray Tracing](https://jcgt.org/published/0003/04/04/).
- [JCGT sampling work](https://jcgt.org/published/0007/04/01/),
  Mark Finch's [GPU Gems water simulation chapter](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models),
  and [Epic's 2013 lighting notes](https://cdn2.unrealengine.com/Resources/files/2013SiggraphPresentationsNotes-26915738.pdf).

These are source acknowledgements, not assertions of a common license.
LearnOpenGL's current official [license statement](https://learnopengl.com/About)
and [repository license](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/LICENSE.md)
identify CC BY-NC 4.0 for code samples unless otherwise specified. The actual
historical source revision, protected expression reused, and any separate
permission must be determined before claiming commercial redistribution
clearance. A reference to a mathematical method alone does not establish copied
code or impose a license on every independent implementation.

### Native libraries and source components

Versions below are declarations from the build recipe or inspected source.
They are not a certification that every bundled binary was built from exactly
that source and configuration. Individual copyright notices remain authoritative.

| Component | Attribution and license evidence |
| --- | --- |
| Qt 5.15.19 | The Qt Company and other rightsholders identified by individual files. See exact-tag [qglobal.h](https://github.com/qt/qtbase/blob/v5.15.19-lts-lgpl/src/corelib/global/qglobal.h) and [LICENSE.LGPL3](https://github.com/qt/qtbase/blob/v5.15.19-lts-lgpl/LICENSE.LGPL3). Commercial and open-source alternatives have their own conditions; this document does not elect one or establish commercial entitlement. |
| FFmpeg 5.1.10 | FFmpeg contributors and individual file rightsholders. [Tagged licensing description](https://github.com/FFmpeg/FFmpeg/blob/n5.1.10/LICENSE.md): LGPL-2.1-or-later for the normal combination, with GPL-2.0-or-later when GPL portions are enabled. The inspected Windows recipe enables GPL and libx264. |
| x264, source archive labeled `0480cb05` | **Copyright (C) 2003–2025 x264 project**, according to the actual bundled `x264.h`. The inspected archive contains GPLv2 COPYING and a GPL-2.0-or-later grant. Preserve individual author notices as well. |
| OpenSSL 3.0.21 | OpenSSL Project contributors and individual rightsholders. [Tagged LICENSE.txt](https://github.com/openssl/openssl/blob/openssl-3.0.21/LICENSE.txt): Apache-2.0. This Windows pin does not establish the version/license of Linux `libssl.so.1.1` or `libcrypto.so.1.1`. |
| libzip 1.11.4 | **Copyright (C) 1999–2020 Dieter Baron and Thomas Klausner**. [Tagged LICENSE](https://github.com/nih-at/libzip/blob/v1.11.4/LICENSE): BSD-3-Clause. |
| OpenAL Soft 1.24.3 | OpenAL Soft contributors and the authors named in individual source files. Tagged [COPYING](https://github.com/kcat/openal-soft/blob/1.24.3/COPYING) and [source header](https://github.com/kcat/openal-soft/blob/1.24.3/alc/alc.cpp): GNU Library GPL version 2 or later. |
| Zstandard 1.5.7 | **Copyright (c) Meta Platforms, Inc. and affiliates. All rights reserved.** The actual bundled source archive has BSD-3-Clause LICENSE, GPLv2 COPYING, and an explicit either-license statement in README. |
| TinyBVH | **Copyright (c) 2024–2026, Jacco Bikker / Breda University of Applied Sciences.** The full MIT notice is in `CppProject/External/Sources/tinybvh/tiny_bvh.h`; see also [official upstream](https://github.com/jbikker/tinybvh). The native implementation includes local changes; exact imported revision remains unverified. |
| SimplexNoise1234 | **Stefan Gustavson, 2003–2005.** The included `.c` and `.h` files explicitly record the original author's February 2011 public-domain release. The [author's source](https://github.com/stegu/perlin-noise/blob/master/src/simplexnoise1234.c) corroborates that declaration. |

Static linking does not remove notice, source, relinking or other applicable
conditions. In particular, the Qt/OpenAL static recipes and the FFmpeg/x264 GPL
configuration require the compliance review described in
[LICENSE_AUDIT.md](LICENSE_AUDIT.md). No general application license is created by
listing these dependencies.

### Components bundled within the pinned Qt source

Qt has its own third-party [attribution inventory](https://github.com/qt/qtbase/tree/v5.15.19-lts-lgpl/src/3rdparty).
The inspected declarations include the following; the exact enabled and linked
set must be matched to the final build.

| Component | Declared version, rightsholders and license |
| --- | --- |
| double-conversion | 3.1.5; V8 project authors; BSD-3-Clause. |
| FreeType | 2.13.3; David Turner, Robert Wilhelm, Werner Lemberg and additional contributors listed in Qt's manifest; FTL or GPL-2.0, with separately licensed portions. |
| HarfBuzz-NG | 11.1.0; Google, Ebrahim Byagowi, Facebook, Mozilla, Codethink, Nokia, Keith Stribley, Martin Hosken/SIL International, Chris Wilson, Behdad Esfahbod, Red Hat, David Turner/Werner Lemberg, Igalia, Matthias Clasen, Khaled Hosny, Adobe, Alexei Podtelezhnikov, and others as stated in individual files; Old MIT license and separately licensed portions. |
| libjpeg-turbo | 3.1.0; D. R. Commander, Thomas G. Lane, Guido Vollbeding and additional contributors in the manifest; IJG and BSD-3-Clause terms. |
| libpng | 1.6.47; PNG Reference Library Authors and the individual holders in LICENSE; Libpng and PNG Reference Library v2 terms. |
| PCRE2 / sljit | 10.45; University of Cambridge and Zoltan Herczeg; BSD-3-Clause with the PCRE2 binary-like-packages exception, and separate sljit BSD-2-Clause notice. |
| zlib | 1.3.1; Jean-loup Gailly and Mark Adler; Zlib license. |
| TinyCBOR | 0.6.1; Copyright (C) 2015–2021 Intel Corporation; MIT. |
| MD4C | 0.5.2; Copyright © 2016–2024 Martin Mitáš; MIT. Enabled in the Alpha.7 Windows Qt build for the release-notes viewer; exact Qt-bundled [license](LICENSES/MD4C-MIT.md) is included. |
| Easing equations | Copyright (c) 2001 Robert Penner; BSD-3-Clause. |

The complete original license texts, copyright lists, exceptions and required
acknowledgements must be retained for the applicable components. The FreeType
FTL and IJG routes include particular acknowledgement requirements. This short
inventory does not replace them or cover all Qt platform/optional subcomponents.

### Fonts

The actual font files in `GmProject/datafiles/Data/Fonts` embed the following
notices and identify **SIL Open Font License 1.1**.

| Files | Embedded copyright and version |
| --- | --- |
| `noto_regular.ttf`, `noto_bold.ttf`, `noto_semibold.ttf` | **Copyright 2015 Google Inc. All Rights Reserved.** Noto Sans 2.000. |
| `notomono_regular.ttf` | **Copyright 2007 Google Inc. All Rights Reserved.** Noto Mono 1.00; internal identifier refers to Droid Sans Mono build 113. |
| `rubik_bold.ttf`, `rubik_medium.ttf` | **Copyright 2015 The Rubik Project Authors (https://github.com/googlefonts/rubik)**. Rubik 2.101. |

The Noto metadata credits Monotype Imaging/Monotype Design Team; Rubik metadata
credits Hubert & Fischer. Keep the original embedded notices. Refer to the
[official OFL 1.1 text](https://openfontlicense.org/open-font-license-official-text/)
and [FAQ](https://openfontlicense.org/ofl-faq/) for bundling, modification and
naming conditions. The OFL does not impose its terms on the application merely
because fonts are bundled. The official FAQ also recognizes embedded license
metadata or an appropriate link for software bundles.

### File-format compatibility and content ownership

[Blockbench](https://github.com/JannisX11/blockbench) is a separate application
with a [GPLv3 license](https://github.com/JannisX11/blockbench/blob/master/LICENSE.MD).
The MotionForge importer references its format/codec behavior; compatibility
does not by itself establish incorporation of GPL application code. The exact
derivation of the adapter remains subject to review. Models and textures have
their own authors and permissions.

[Prisma3D](https://prisma3d.net/) is a separate proprietary application with its
own [terms](https://prisma3d.net/terms-of-use-general-terms-and-conditions/).
The MotionForge reader's observed-file compatibility is not a redistribution of
the Prisma3D app established by this audit, an official endorsement, or proof of
a clean-room process. Application/store terms, user-created content rights and
third-party asset rights must be evaluated separately.

### GitHub updater

The updater is included in the audited main snapshot through
[PR #5](https://github.com/KBRDevUz/MotionForge/pull/5). Its
[seven native implementation/bridge files](https://github.com/KBRDevUz/MotionForge/commit/217bc9b0918714100f262ab7ef3e678b0a52e33e)
reuse Qt Core/Widgets/Network, libzip and standard-library facilities, with
Windows Credential Manager access through the Windows `Advapi32` API. No new
bundled third-party library or GitHub SDK was identified in the inspected
updater files and corresponding CMake change. No separate license grant or
third-party copyright notice was found in those files; this is not proof of
independent derivation or a new application-wide license. Existing dependency
conditions and the unresolved contribution/application permissions continue to
apply.

### Inno Setup — Alpha.2 Windows packaging

Optional Windows Setup packages are compiled with the official
[Inno Setup](https://jrsoftware.org/isinfo.php) tool. Inno Setup is by
**Jordan Russell**, with portions by **Martijn Laan**, and retains its own
[Inno Setup License](https://github.com/jrsoftware/issrc/blob/main/license.txt).
The MotionForge installer script and launcher do not establish authorship of
Inno Setup's compiler or generated installer/uninstaller runtime. Existing
runtime copyright notices and website addresses must remain intact; modified
upstream versions must be identified as modified. The exact compiler version
used for a package is recorded in `installer-verification.json`.

This acknowledgement supplements the historical audit rather than declaring
that Inno Setup was part of its original snapshot. Inno Setup's permissions do
not resolve the separate application, dependency or asset findings above.

### Unverified asset, runtime and tool permissions

The Minecraft resource archives, render textures, splash images, sprites,
models, branding artwork, Shady executable, prebuilt CppGen executables, legacy
DLLs, platform libraries and Microsoft runtime require the additional evidence
listed in [LICENSE_AUDIT.md](LICENSE_AUDIT.md). Their inclusion is not a statement
that MotionForge owns them or that they share one license.

Jom is a build tool with an upstream
[GPLv3 license file](https://github.com/qt-labs/jom/blob/master/LICENSE.GPL);
the bundled 1.1.7 ZIP's exact provenance and source/notice delivery remain
unverified. Tool execution and redistribution of the tool are separate issues.

No third-party trademark, logo, endorsement or exclusive ownership is granted
by this document. Existing notices and the terms of each actual component
continue to govern their respective works.
