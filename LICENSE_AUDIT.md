# MotionForge licensing and provenance audit

**Audit date:** 2026-12-15  
**Status:** Public and commercial redistribution permissions are **not established** for the complete application or repository. This is a factual evidence audit, not a new license, a license election, a transfer of copyright, or release approval.

## Scope and evidence standard

The principal snapshot is MotionForge commit [`a7a51232f4ccf96685bc4919ec0d2d3f5c622585`](https://github.com/KBRDevUz/MotionForge/tree/a7a51232f4ccf96685bc4919ec0d2d3f5c622585), tree `5ac4430e24bc2b4292f1a0f12f64be80b9c5c841`. Its complete, nontruncated file inventory contains **8,078 files**. The updater was merged into main through [PR #5](https://github.com/KBRDevUz/MotionForge/pull/5) on 2026-12-15; the merge tree is identical to the previously reviewed PR head `2bd5d5009a07b7166b4d45b7884db04ac8a93df9`. The audit was advanced from the earlier `9e620114e1ac92487c4ffa5e7b53b402e881affc` snapshot by reviewing the 19 changed paths, including nine added files. Separately tracked native build repairs are outside this pinned baseline.

Inspection covered the whole filename inventory; the first 80 lines of all **191 native C/C++ source and header files**; all 70 fragment shader files; setup/build/packaging declarations; selected dependency call sites; official license and attribution files; the actual bundled x264, Zstandard and Jom archive inventories; and embedded metadata in all six bundled TTF files. The 184 native files scanned at the earlier snapshot have identical Git blob identities in the merged tree; the seven added updater native files were fetched at the merge commit and scanned in full for includes, copyright/license notices and provenance references. Archive and font evidence was compared with its Git blob identity. This does **not** claim a complete line-by-line originality examination of every GML script, image, binary, archive member, or historical contribution.

The labels used below have narrow meanings:

- **VERIFIED:** The stated file, metadata, license text, header, configuration declaration, or ancestry relationship was directly inspected. This does not automatically prove that a shipped binary corresponds to that source.
- **CONDITIONAL:** A primary license provides a permission or compliance route if its scope and conditions actually apply to the component being distributed.
- **UNVERIFIED:** The necessary permission, exact version, provenance, source-to-binary correspondence, derivation, or compliance evidence has not been established.

The documentation change is confined to Markdown files; it does not modify application source or existing license text. Build repairs and their validation are tracked separately in [ARCHITECTURE.md](ARCHITECTURE.md). A release-preparation follow-up examined the inherited Windows installer EULAs, their GameMaker selection and the native packaging rules at build commit [`894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b`](https://github.com/KBRDevUz/MotionForge/tree/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b). This audit does not grant missing permissions or certify a release. The original contents of [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) remain intact, followed by additional attribution and context.

## 1. Upstream ancestry and the missing application-wide grant

### Exact MI SU import

The MotionForge import commit [`b6469d759af248f35932bc05ea14ce417d4d16a6`](https://github.com/KBRDevUz/MotionForge/commit/b6469d759af248f35932bc05ea14ce417d4d16a6) and MI SU upstream commit [`0cec786f56bc880461a6dca681d5da601c83bbb0`](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build/commit/0cec786f56bc880461a6dca681d5da601c83bbb0) have the **same tree**, `7023a692c39c27aa293c66871ff75b1eeee26eef`. The import commit retains both the prior MotionForge parent and the MI SU parent. The recorded import workflow names the MI SU repository and its `2.1-Misu` branch. These facts establish substantial inherited code and history, rather than a newly authored replacement for the Mine-imator engine. [Evidence: import commit and `.github/workflows/import-misu.yml` at the audited snapshot.]

The main tree contains `LICENSES/Apache-2.0.txt` and shader notices but **no repository-wide LICENSE file**. The Apache text is associated with identified tone-mapping components; its presence does not apply Apache-2.0 to the entire application. The official Mine-imator [license question, issue #38](https://github.com/stuffbydavid/Mine-imator/issues/38), was open with no comments at review time. It supplies no author permission.

### Inherited GameMaker installer EULAs

Two additional license-named files exist in the audited tree: [`GmProject/options/windows/License.txt`](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/options/windows/License.txt) and [`GmProject/options/windows/installer/license.txt`](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/options/windows/installer/license.txt). Both have Git blob `e24657f6f89ae53b21b308eef571855df18705ce`, also present in the [imported MI SU installer](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build/blob/0cec786f56bc880461a6dca681d5da601c83bbb0/GmProject/options/windows/installer/license.txt). They contain an **unversioned GameMaker-branded application end-user agreement**, identifying YoYo Games Ltd's rights in GameMaker. The GameMaker [`option_windows_license` setting](https://github.com/KBRDevUz/MotionForge/blob/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b/GmProject/options/windows/options_windows.yy) explicitly selects the second file. These are inherited installer terms, not a verified source-code license for MotionForge.

The text permits personal or commercial installation/use subject to any applicable license fee, while restricting redistribution, modification and reverse engineering except as expressly permitted, and requiring preservation of notices. Permission to **use** an application commercially is not permission to redistribute a modified fork or its source. No dated or numbered license version is stated. The text's GameMaker ownership assertion does not establish that YoYo Games owns the entire MotionForge application or that MotionForge's creator owns inherited code.

The inspected [native CMake install rules](https://github.com/KBRDevUz/MotionForge/blob/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b/CppProject/CMakeLists.txt) and [portable packaging script](https://github.com/KBRDevUz/MotionForge/blob/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b/tools/release/package-windows.ps1) do not select these GameMaker installer files. A GameMaker runtime was not established as part of the native executable. Whether this inherited agreement was adopted for MotionForge, applies to a particular deliverable, or is enforceable in that context remains **UNVERIFIED**; this audit neither adopts nor removes it. If such terms are proposed for distribution, their restrictions must be reconciled with any applicable GPL/LGPL modification, redistribution and relinking permissions. The files do not resolve the missing grant for the complete inherited application.

### Historical MIT evidence is real but bounded

The official Mine-imator repository has an MIT license at commit [`d953fc8163e734a9e91cc43dd5ddb8d04c7de69a`](https://github.com/stuffbydavid/Mine-imator/blob/d953fc8163e734a9e91cc43dd5ddb8d04c7de69a/LICENSE), with **Copyright (c) 2018 David Norgren**. Its license blob is `a01d701266ff57b0b691a7675c92c45f7e9a3a06`. Official history then records the 2023-03-01 `2.0.0` commit, `6d48eaff04abcd550b0cd056ee216faf43bf6d08`; its root tree contains no LICENSE. This conclusion comes from official files and Git history, not a later fork's licensing assertion.

Removing a license from a later tree is not evidence that an earlier grant was retroactively revoked. Conversely, an earlier MIT file is not sufficient evidence that all later 2.x code, MI SU modifications, newly added contributors' work, or bundled assets were covered by that earlier grant. The required next evidence is per-file lineage to covered material and/or explicit grants from the relevant rightsholders for later contributions. **The license of the complete inherited 2.x/MI SU application remains UNVERIFIED.**

A public repository, visible source, fork, contributor name, or repository owner's acceptance of a commit is not itself a blanket permission to redistribute or commercially relicense every included work. GitHub's [official repository licensing guidance](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository) distinguishes an actual license grant from the limited viewing/forking permissions associated with public repositories.

### Integration authorship and ownership

MotionForge commits establish integration work, feature changes, branding, build work and documentation attributable to their recorded contributors. They do not transfer the original engine's copyright. A contributor may have rights in their own additions while the combined application remains dependent on upstream permissions. Commit metadata is evidence of a recorded contribution, not a legal authorship adjudication. AI assistance likewise supplies no proof that an adapter is independently derived, that third-party expression was not reproduced, or that someone owns exclusive rights to all generated output.

## 2. Native dependency and tool inventory

The following versions are **VERIFIED declarations in the Windows setup recipe or included source**, not a certification of every prebuilt library. Review [Setup.ps1](Setup.ps1), [Setup.sh](Setup.sh), [CppProject/CMakeLists.txt](CppProject/CMakeLists.txt), and the listed primary license files together.

| Component and declared version | Observed use or delivery | Verified license evidence | Conditions and outstanding evidence |
| --- | --- | --- | --- |
| Qt 5.15.19, tag `v5.15.19-lts-lgpl` | Windows recipe builds static Qt with static runtime; Widgets, Gui, GuiPrivate and Network are linked | Exact-tag [LGPLv3 text](https://github.com/qt/qtbase/blob/v5.15.19-lts-lgpl/LICENSE.LGPL3) and [qglobal.h](https://github.com/qt/qtbase/blob/v5.15.19-lts-lgpl/src/corelib/global/qglobal.h) describe commercial and open-source alternatives | Applicable per-file/module license choice, all bundled notices, library source, and a compliant relinking/install-information route are required. A commercial license entitlement is **UNVERIFIED**. |
| FFmpeg 5.1.10 | Native audio decoding and video encoding/muxing; Win32/Win64 `.a` libraries | Tagged [LICENSE.md](https://github.com/FFmpeg/FFmpeg/blob/n5.1.10/LICENSE.md): predominantly LGPL-2.1-or-later; optional GPL parts change the combination to GPL-2.0-or-later | The recipe enables GPL and libx264. Exact supplied binary configuration and corresponding source are **UNVERIFIED**. Component-specific notices, including IJG material where present, also matter. |
| x264, archive revision label `0480cb05` | Recipe builds a static library; Windows trees contain `libx264.lib` | Actual included archive contains GPLv2 COPYING and a GPL-2.0-or-later header, Copyright (C) 2003–2025 x264 project | Commercial distribution under GPL is possible subject to its conditions. Any separate commercial entitlement and the archive/prebuilt/revision correspondence are **UNVERIFIED**. |
| OpenSSL 3.0.21 | Windows Qt recipe uses linked OpenSSL and supplied `libssl.lib`/`libcrypto.lib`; networking code uses Qt SSL | Exact [3.0.21 LICENSE.txt](https://github.com/openssl/openssl/blob/openssl-3.0.21/LICENSE.txt): Apache-2.0 | Retain license and applicable copyright/NOTICE information; identify modifications. Verify actual linked library versions. The Windows source pin does not identify Linux SSL binaries. |
| libzip 1.11.4 | ZIP access in file library and Prisma archive reader; static build recipe | Tagged [LICENSE](https://github.com/nih-at/libzip/blob/v1.11.4/LICENSE): BSD-3-Clause; Copyright (C) 1999–2020 Dieter Baron and Thomas Klausner | Source and binary redistributions must retain the specified notices/disclaimer; no endorsement permission is conferred. Verify supplied `zip.lib` provenance. |
| OpenAL Soft 1.24.3 | Native sound playback; recipe requests a static library | Tagged [COPYING](https://github.com/kcat/openal-soft/blob/1.24.3/COPYING) is GNU Library GPL v2; [source header](https://github.com/kcat/openal-soft/blob/1.24.3/alc/alc.cpp) grants version 2 or later | **LGPL-2.0-or-later**, not an assumed LGPL-2.1-only label. Static distribution needs the applicable library-source/relinking permissions and materials. Exact library/source correspondence remains **UNVERIFIED**. |
| Zstandard 1.5.7 | `ZSTD_compressStream2`/`ZSTD_decompress`; supplied static library | Actual bundled archive: BSD-3-Clause LICENSE and GPLv2 COPYING; README explicitly offers either. Copyright (c) Meta Platforms, Inc. and affiliates | A BSD compliance route exists for covered code, with notices retained; applicable third-party subfiles must still be checked. Archive-to-binary correspondence is **UNVERIFIED**. |
| TinyBVH | Header implementation compiled by `Asset/VertexBuffer.cpp`; BVH construction and ray intersection, including local backface-culling changes | Bundled `tiny_bvh.h`: MIT, Copyright (c) 2024–2026 Jacco Bikker / Breda University of Applied Sciences; corroborated by [official upstream](https://github.com/jbikker/tinybvh) | Keep the full copyright and permission notice with copies/substantial portions. Exact imported revision and local modification history are **UNVERIFIED**; do not infer a version from the current upstream release. |
| SimplexNoise1234 | `Library/MathLib.cpp` includes the C implementation and exposes 1D–4D noise functions | Both included headers and [author's source](https://github.com/stegu/perlin-noise/blob/master/src/simplexnoise1234.c) identify Stefan Gustavson, 2003–2005, and an explicit February 2011 public-domain release | Preserve provenance. The actual author's dedication is the evidence; the comment about an earlier GPL period does not mean this inspected copy must be labeled GPL. |
| Jom 1.1.7 | Build tool, supplied as a ZIP containing `jom.exe` | Current official [Jom LICENSE.GPL](https://github.com/qt-labs/jom/blob/master/LICENSE.GPL) is GPLv3; actual bundled ZIP contains five entries and no license/source file | Exact 1.1.7 binary/source/license correspondence is **UNVERIFIED**. GPL tool use alone does not license its compiled output; distributing the tool itself is a separate question. |
| Microsoft `vcomp140.dll` | Bundled Windows OpenMP runtime | Microsoft's [Visual C++ redistribution rules](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files) | Provenance and coverage by the applicable licensed Visual Studio redistributable terms are **UNVERIFIED**. A Microsoft binary is not licensed under the application's open-source notices merely by inclusion. |

Actual call sites establish that these are substantive dependencies: `Asset/Sound.cpp` uses FFmpeg decoding/resampling and OpenAL playback; `Library/MovieLib.cpp` uses FFmpeg encoding, scaling and muxing; `Library/FileLib.cpp` and `Prisma/PrismaArchive.cpp` use libzip; `Compress.cpp` uses zlib and Zstandard; and `Asset/Font.cpp` calls FreeType directly. File extensions alone were not used to prove static linking.

### Static Qt/OpenAL and FFmpeg/x264 implications

The Windows recipe includes Qt flags `-static -static-runtime -openssl-linked`, bundled png/jpeg/zlib/harfbuzz/pcre/double-conversion, and a static OpenAL recipe. Under the Qt LGPLv3 route, §4 requires the relevant notices and license copies and a qualifying combination/relinking route. For a static combination, that normally means Minimal Corresponding Source plus Corresponding Application Code in a usable form, which can include appropriate application object code, together with terms allowing recombination and reverse engineering for debugging library modifications. Installation Information is required where the license's conditions call for it. A notice file alone does not provide those materials. The inspected OpenAL Library GPL v2 §6 similarly addresses library source and relinking materials and permissions.

This does **not** establish that static Qt automatically requires purchasing a commercial license or publishing every independent application source file. It establishes that a valid license route and actual fulfillment must be documented. The missing upstream application grant is a separate gate that cannot be solved by choosing a Qt license.

The FFmpeg recipe expressly uses `--enable-gpl` and `--enable-libx264`. Therefore an audit cannot describe that recipe as producing an LGPL-only FFmpeg combination. GPL distribution can include commercial distribution, but the applicable copyleft, source delivery, notice and licensing conditions must be satisfied for the combined work where they apply. A source archive with a similar filename is not proof of complete corresponding source, patches, build scripts or configuration for the distributed binary. [Primary explanation: FFmpeg's tagged license above and its [legal page](https://ffmpeg.org/legal.html).]

Compatibility must be checked at the **actual license-version** level. The Apache Software Foundation explains [Apache-2.0/GPL compatibility](https://apache.org/licenses/GPL-compatibility.html): the relevant compatibility route is GPLv3, not GPLv2-only. The tagged FFmpeg license also contains a general OpenSSL warning; this audit does not apply that older blanket wording to OpenSSL 3.0.21 without examining its actual Apache-2.0 terms. No GPLv3 election, proprietary licensing entitlement, or whole-project relicensing has been performed or established by this audit.

### Qt's bundled components have their own notices

Pinned Qt 5.15.19 [third-party attribution files](https://github.com/qt/qtbase/tree/v5.15.19-lts-lgpl/src/3rdparty) and their corresponding license texts were inspected. These are **source-tree version declarations**; the final configured/link inventory remains to be matched.

| Component | Declared version and license | Attribution/retention point |
| --- | --- | --- |
| double-conversion | 3.1.5; BSD-3-Clause | V8 project authors; preserve the original LICENSE and file notices. Qt metadata and individual notice date ranges need not be identical. |
| FreeType | 2.13.3; FTL or GPL-2.0, plus separately licensed subcomponents | David Turner, Robert Wilhelm, Werner Lemberg and the other authors listed in Qt's manifest. The FTL route includes a product-documentation acknowledgement. BDF/PCF and embedded gzip notices also exist. |
| HarfBuzz-NG | 11.1.0; its COPYING describes the Old MIT license | Many named contributors, including Google, Ebrahim Byagowi, Facebook, Mozilla, Behdad Esfahbod, Red Hat and others; preserve the complete list rather than replacing it with a single company. |
| libjpeg-turbo | 3.1.0; IJG and BSD-3-Clause | IJG notices include Thomas G. Lane and Guido Vollbeding; libjpeg-turbo has additional contributors. Binary documentation must carry the applicable IJG acknowledgement. |
| libpng | 1.6.47; Libpng and PNG Reference Library v2 terms | PNG Reference Library Authors and the individual copyright holders in LICENSE. |
| PCRE2 / sljit | 10.45; BSD-3-Clause with PCRE2 binary-like-packages exception; sljit BSD-2-Clause | University of Cambridge and Zoltan Herczeg; retain the actual exception and separate sljit notice. |
| zlib | 1.3.1; Zlib | Jean-loup Gailly and Mark Adler; preserve source notices, do not misrepresent origin, identify altered versions. |
| TinyCBOR | 0.6.1; MIT | Intel Corporation, 2015–2021, according to the pinned attribution file. |
| MD4C | 0.5.2; MIT | Martin Mitáš, 2016–2024; inclusion depends on enabled Qt functionality. |
| Easing equations | Robert Penner implementation; BSD-3-Clause | Copyright (c) 2001 Robert Penner, according to the pinned attribution file. |

This table is not the complete legal bundle for Qt: the tree also contains other attribution files, platform support code and optional components. Exact build feature selection, direct private-header use, retained license texts and required notices must be inventoried for the shipped build.

### Linux and macOS require separate binary audits

The Linux CMake install rule includes `External/Linux/*.so*`. The inventory contains filename-labeled `libssl.so.1.1`, `libcrypto.so.1.1`, `libomp.so.5`, `libmtdev.so.1`, XCB helpers and xkbcommon libraries. Their exact versions, license variants, modifications and source correspondence are **UNVERIFIED**. In particular, a Windows OpenSSL 3.0.21 source pin does not establish an Apache-2.0 license for the bundled Linux SSL 1.1 binaries.

For macOS, the recipe uses a supplied `libomp.dylib` for x86_64 and a Homebrew runtime for arm64, with an install-path adjustment. Those binaries require their own version, provenance and notice checks. A filename or dependency family is insufficient to substitute a current upstream license for an unidentified older binary.

### Commercial permission and source-delivery conclusions

The matrix below concerns the identified **covered material**, subject to its
actual license and scope. It does not license the complete MotionForge
application. Source-delivery obligations generally discussed here are triggered
by the applicable distribution/conveyance conditions; they are not a universal
requirement to publish private development on GitHub. Rights in rendered output,
models, textures and other content require their own assessment.

| Covered component or source | Commercial permission under the verified terms | Source, relinking and notice consequences |
| --- | --- | --- |
| Historically MIT-covered Mine-imator material; TinyBVH; MIT tone-mapping sources; TinyCBOR and MD4C where included | **CONDITIONAL: yes** for material actually within the relevant MIT grant. Historical coverage of later Mine-imator code remains **UNVERIFIED**. | MIT does not generally require publication of application source. Retain the full copyright and permission notice. A missing grant for other code cannot be repaired by retaining an MIT notice. |
| libzip; Zstandard under its BSD option; double-conversion; easing; PCRE2/sljit under their actual BSD notices/exceptions | **CONDITIONAL: yes** for covered material. No Zstandard license choice for the whole project is made here. | No general source-publication requirement from these BSD terms. Preserve required source/binary notices and disclaimers, no-endorsement restrictions where present, and the actual PCRE2 exception. |
| AgX; PBR Neutral; Windows OpenSSL 3.0.21 under Apache-2.0 | **CONDITIONAL: yes**. | No general application-source-publication duty from Apache-2.0 alone. Deliver the license, retain relevant notices, identify modified files and retain applicable NOTICE attribution. Combination with other licenses still needs compatibility review. |
| Qt under the inspected LGPLv3 alternative | **CONDITIONAL: yes**, if that alternative covers the relevant Qt code and its conditions are met. Separate commercial entitlement is **UNVERIFIED**. | For the static combination, establish the §4 source/relinking route, usable application code or objects, permissions and any required installation information. This is not an automatic requirement to publish all independent application source. |
| OpenAL Soft under Library GPL v2 or a permitted later version | **CONDITIONAL: yes** under the applicable version and conditions. | Static distribution requires the applicable library-source/relinking materials and permissions, notices and license delivery. Verify the actual version choice and corresponding library source. |
| FFmpeg recipe with GPL enabled and x264 | **CONDITIONAL: commercial distribution is permitted by GPL**, provided applicable obligations and whole-combination compatibility are satisfied. Exact supplied binaries remain **UNVERIFIED**. | Applicable copyleft and complete corresponding source/build information must accompany or be supplied through a qualifying license mechanism. A generic upstream link, a source filename or an unrelated archive is insufficient. |
| FreeType | **CONDITIONAL: yes** under an applicable FTL or GPL option. | FTL requires its notices/acknowledgement and does not generally demand application-source publication; the GPL option has GPL obligations. Separately licensed portions need their own notices. No option is elected for the complete application here. |
| HarfBuzz; zlib; libpng; libjpeg-turbo/IJG | **CONDITIONAL: yes** under their respective inspected permissive terms. | No general application-source-publication duty from these component terms. Preserve actual notices, identify changes where required, and supply the applicable IJG acknowledgement; do not replace distinct licenses with a generic MIT label. |
| Noto Sans, Noto Mono and Rubik under OFL 1.1 | **CONDITIONAL: commercial bundling is permitted**, subject to OFL conditions, including restrictions on selling font software by itself. | Preserve font copyright/license information and comply with modification/name requirements. OFL is not application copyleft and does not by itself require the application's source. |
| Inspected SimplexNoise1234 copy | The original author's **VERIFIED public-domain dedication** expressly allows unrestricted use. | No source-delivery condition is stated in that dedication; retain provenance and avoid claiming authorship of the original implementation. |
| Blockbench application or any proven copied GPLv3 application code | **CONDITIONAL: GPL permits commercial distribution** of covered code with its conditions. | Applicable GPLv3 source/copyleft duties must be evaluated if covered code is incorporated or distributed. Format compatibility alone does not establish that these duties apply to the MotionForge adapter. |
| Prisma3D application/store material; imported user or third-party content | **UNVERIFIED for any proposed redistribution**; the proprietary app/store terms and each content owner's permissions must be distinguished. | No app/source redistribution right is established by implementing an importer or possessing a sample. The importer’s derivation and each asset's grant require separate evidence. |
| Current LearnOpenGL code-sample grant; other unresolved rendering references | Current default LearnOpenGL code terms are **noncommercial**; a historical or separate commercial grant for any actual reuse is **UNVERIFIED**. Other unresolved reference permissions are **UNVERIFIED**. | Exact reused expression, source revision and governing terms must be established before stating source/notice obligations for the adaptation or its combined application. |
| Jom and other bundled tool/runtime binaries | Jom's upstream GPL supports conditional commercial distribution of covered tool code; the exact supplied Jom, Shady, CppGen, legacy DLL and runtime permissions are **UNVERIFIED** where provenance/terms are missing. | Distributing a GPL tool requires its applicable source/notice compliance; merely using it to compile does not by itself place the output under GPL. Other tools/runtimes require their actual terms. |
| Inherited GameMaker Windows installer EULA, unversioned | The text permits conditional commercial **use** of an application; its adoption/applicability to native MotionForge is **UNVERIFIED**. | It restricts redistribution, modification and reverse engineering except as expressly permitted and requires preservation of notices. It does not supply a source/fork redistribution grant or replace dependency licenses. |
| Complete Mine-imator 2.x/MI SU inheritance, later MotionForge additions, unresolved artwork/Minecraft assets | **UNVERIFIED** as a complete redistributable or commercially licensable package. Contributor activity is not a blanket grant. | The applicable license, authority and scope must first be established. No audit table can elect a license for code or assets whose rightsholders' permissions are missing. |

## 3. Shader provenance and notice gaps

The two original notices describe AgX/AgX Punchy and PBR Neutral. The complete fragment-shader scan found additional source references in `common_color`, `common_material`, `common_util` and `common_raytrace`.

| Code in MotionForge | Primary attribution/license evidence | Remaining evidence |
| --- | --- | --- |
| AgX/AgX Punchy | [Filament ToneMapper.cpp](https://github.com/google/filament/blob/main/filament/src/ToneMapper.cpp), Copyright (C) 2021 The Android Open Source Project, Apache-2.0; local shader records adaptation | Exact adapted upstream revision and completeness of retained notices. |
| PBR Neutral | [Khronos reference](https://github.com/KhronosGroup/ToneMapping/blob/main/PBR_Neutral/pbrNeutral.glsl) and its [REUSE declaration](https://github.com/KhronosGroup/ToneMapping/blob/main/.reuse/dep5): Apache-2.0 | Existing local notice says 2023; inspected current REUSE record says 2024 The Khronos Group, Inc. Both facts are recorded without rewriting the old notice. Exact adaptation revision remains **UNVERIFIED**. |
| ACES fit | Local comment credits Stephen Hill via [BakingLab ACES.hlsl](https://github.com/TheRealMJP/BakingLab/blob/master/BakingLab/ACES.hlsl); [BakingLab LICENSE](https://github.com/TheRealMJP/BakingLab/blob/master/LICENSE) is MIT, Copyright (c) 2016 MJP | Retain the full applicable MIT notice and source-specific credits; establish adapted revision. |
| Uchimura / Gran Turismo | Local comment names [yaoling1997/GT-ToneMapping](https://github.com/yaoling1997/GT-ToneMapping); its [LICENSE](https://github.com/yaoling1997/GT-ToneMapping/blob/main/LICENSE) is MIT, Copyright (c) 2023 yaoling1997 | Exact adaptation and notice completeness. |
| Hable / Uncharted 2 | Local comment credits John Hable via [tizian/tonemapper](https://github.com/tizian/tonemapper); [LICENSE.txt](https://github.com/tizian/tonemapper/blob/master/LICENSE.txt) is MIT, Copyright (c) 2022 Tizian Zeltner | Exact adaptation and notice completeness. |
| GT7 curve | The referenced Filament file contains a **separate embedded MIT notice**, Copyright (c) 2025 Polyphony Digital Inc., for the GT7 implementation | Preserve this separate notice; the top-level Filament Apache notice is not a replacement for it. Exact adapted revision remains **UNVERIFIED**. |

Apache-2.0 distribution conditions include license delivery, retention of relevant notices, identification of changed files, and applicable NOTICE attribution. MIT requires retaining its copyright and permission notice with copies or substantial portions. Adding a list of source links is useful attribution but does not by itself complete either license's delivery obligations. [Primary text: [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0) and the component MIT files linked above.]

Other rendering references require a separate expression/derivation review:

- `common_material` and `common_util` cite Joey de Vries's LearnOpenGL PBR/IBL material. The current official [About page](https://learnopengl.com/About) and [repository LICENSE.md](https://github.com/JoeyDeVries/LearnOpenGL/blob/master/LICENSE.md) state **CC BY-NC 4.0** for code samples unless otherwise indicated. The exact historical revision, whether protected code expression was copied, and any separate permission are **UNVERIFIED**. This is a material commercial-distribution question, not proof that every implementation of the described equations is noncommercial.
- `common_raytrace` describes substantial reliance on Morgan McGuire and Michael Mara's [Efficient GPU Screen-Space Ray Tracing](https://jcgt.org/published/0003/04/04/). Other comments link [JCGT sampling work](https://jcgt.org/published/0007/04/01/), [GPU Gems water simulation by Mark Finch](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models), and [Epic's 2013 lighting notes](https://cdn2.unrealengine.com/Resources/files/2013SiggraphPresentationsNotes-26915738.pdf). The applicable code/artifact licenses and exact derivations were not resolved by merely observing these URLs.
- The Lottes curve comment cites [Timothy Lottes's published presentation](https://gpuopen.com/wp-content/uploads/2016/03/GdcVdrLottes.pdf) and says it was independently expressed from an equation. That is a source comment, not independent proof of the development process. Mathematical reference, code reuse and artwork reuse must be evaluated separately.

These unresolved references must not be relabeled MIT, Apache, public domain or wholly MotionForge-authored without evidence.

## 4. Bundled fonts and other assets

### Font evidence from the actual files

The six TTF files in `GmProject/datafiles/Data/Fonts` were read directly; their Git blob identities were checked. All six embed an **SIL Open Font License 1.1** notice and an OFL URL.

| Files | Embedded family/version | Embedded copyright |
| --- | --- | --- |
| `noto_regular.ttf`, `noto_bold.ttf`, `noto_semibold.ttf` | Noto Sans 2.000; source marker `20170915:90ef993387c0` | Copyright 2015 Google Inc. All Rights Reserved. |
| `notomono_regular.ttf` | Noto Mono 1.00; internal identifier refers to Droid Sans Mono build 113 | Copyright 2007 Google Inc. All Rights Reserved. |
| `rubik_bold.ttf`, `rubik_medium.ttf` | Rubik 2.101 | Copyright 2015 The Rubik Project Authors (https://github.com/googlefonts/rubik) |

The [official OFL text](https://openfontlicense.org/open-font-license-official-text/) permits bundling with software and commercial distribution under its conditions; font software cannot be sold by itself, and reserved-name/modification rules may apply. It does not impose the font license on the application. Preserve the actual embedded notices, verify any font modifications and Reserved Font Name implications, and provide accessible license information.

The [official OFL FAQ, §1.10](https://openfontlicense.org/ofl-faq/), recognizes license metadata or an appropriate metadata link when fonts are bundled with software. Consequently, absence of a separate OFL.txt in the inspected tree **alone does not establish noncompliance**. Supplying a readily accessible full notice/license bundle remains a sensible distribution step, but this audit has not changed or replaced the font licenses.

### Asset and proprietary-tool gaps

The file inventory includes Minecraft resource ZIPs and metadata under `Data/Minecraft`, render textures, splash images, sprites, models and schematic-related assets. Exact authorship, source, modification history and redistribution permission for the asset collection are **UNVERIFIED**. A Minecraft version label is not proof that a resource pack is original work or freely redistributable. Mojang/Microsoft's [current usage guidelines](https://www.minecraft.net/en-us/usage-guidelines) distinguish permitted uses from redistribution of their game files; a permission concerning rendered videos does not automatically license a bundled texture/model collection.

The Shady extension contains `Shady.exe`; its inspected `Shady.yy` identifies version 1.4.0 but has empty author and license fields. The tool's author, exact terms and redistribution rights are **UNVERIFIED**. Similarly, bundled `file.dll`, `movie.dll` and `window.dll`, plus prebuilt CppGen executables, require provenance and binary/source correspondence checks. A native source counterpart does not by itself prove that a supplied binary was built from it.

GameMaker project files establish a development format/tool relationship; this audit did not establish that the native executable redistributes a GameMaker runtime. The inherited installer EULAs and their limited applicability evidence are described in section 1. Relevant tool/SDK permissions should be checked for their actual use, without inventing a runtime dependency.

Application-icon resources and branding changes establish the chosen artwork in the project. They do not establish an external artwork license, provider terms, exclusive ownership, trademark permission or permission to redistribute every source image. Those rights remain **UNVERIFIED** where no grant was supplied. Private artwork references and user-provided fixture identities are deliberately excluded from this document.

## 5. Blockbench, Prisma3D and new feature provenance

### Blockbench format compatibility

The audited main tree introduces `BlockbenchModel.cpp` in [commit `9cdf0389262e876e6a61658ead821c0ed4d5d668`](https://github.com/KBRDevUz/MotionForge/commit/9cdf0389262e876e6a61658ead821c0ed4d5d668), recorded under KBRDev. The import documentation links official Blockbench codec/model/animation sources and describes synthetic fixtures based on the codec. The implementation also reuses this repository's `PrismaGeometry.hpp` triangulation.

The **Blockbench application** has a [GPLv3 LICENSE.MD](https://github.com/JannisX11/blockbench/blob/master/LICENSE.MD). Supporting the `.bbmodel` format is a different fact from incorporating GPL application code. Compatibility alone does not establish GPL coverage of an importer; copying or adapting covered source can create obligations. No upstream copyright block was found in the inspected adapter headers, but absence of a notice is not evidence of originality. Exact derivation and any copied expression remain **UNVERIFIED**. User model/texture rights also remain distinct from the editor's license.

### Prisma3D format compatibility

The Prisma reader's recorded introduction is [commit `93eb303705d3ae94f488cdf369b873bd1a0b550d`](https://github.com/KBRDevUz/MotionForge/commit/93eb303705d3ae94f488cdf369b873bd1a0b550d), followed by mesh, scene, animation, skinning and precision/binding work. Documentation describes observed-file compatibility and a native MessagePack reader, including inferred animation behavior. It does not establish an official format agreement or a clean-room development process.

Prisma3D's [official terms](https://prisma3d.net/terms-of-use-general-terms-and-conditions/) treat its application/store materials and users' own content separately. The app is proprietary; its restrictions must not be converted into an unsupported statement that every independently written importer or every imported user creation is prohibited or noncommercial. Conversely, owning a sample file does not prove permission to redistribute the app, store assets or third-party content. No Prisma3D app binary was identified in the inspected importer paths; authorship/derivation and specific content permissions remain **UNVERIFIED**.

### GitHub updater integration

The merged updater was introduced by [commit `217bc9b0918714100f262ab7ef3e678b0a52e33e`](https://github.com/KBRDevUz/MotionForge/commit/217bc9b0918714100f262ab7ef3e678b0a52e33e), recorded under KBRDev, and incorporated through PR #5. The seven added native files are `Gml/UpdateFunc.cpp` and the `UpdateCore`, `UpdateDialog` and `UpdateNetwork` `.cpp`/`.hpp` pairs under `CppProject/Update`. No separate copyright, SPDX, third-party license or source-adaptation notice was found in those inspected files. This absence is not proof of originality and supplies no new project-wide license.

The sources reuse the existing Qt Core/Widgets/Network functionality, libzip and standard-library facilities. Windows credential storage calls `CredReadW`, `CredWriteW` and `CredDeleteW`; the CMake change links the Windows `Advapi32` system API. No additional bundled third-party library or GitHub SDK was identified in these seven files or the corresponding CMake change. This does not certify the entire binary dependency closure. Applicable Qt/libzip conditions, platform SDK/runtime terms and contribution permissions still apply. Sources: [updater directory at the audited merge](https://github.com/KBRDevUz/MotionForge/tree/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Update), [native bridge](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Gml/UpdateFunc.cpp) and [CMake file](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/CMakeLists.txt).

The updater's download, hash and installation checks do not establish permission to distribute the downloaded application or its bundled assets. Its inclusion in main changes the audited feature inventory, not the unresolved application-wide licensing conclusion.

### Physics, weather and cinematic features

The inspected physics implementation uses standard-library headers and a local solver; no Bullet, Jolt or PhysX implementation/dependency was identified in that file. This is a bounded source observation, not a universal originality guarantee. Weather and cinematic camera changes extend the inherited GML, timeline and rendering architecture. Their integration commits do not confer ownership of the underlying engine, and no new project-wide license was inferred for these additions.

## 6. Public-distribution readiness: evidence still required

### Evidence from the successful Windows packaging path

The Windows build at `894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b` passed compilation and packaging in [run 49449597114](https://github.com/KBRDevUz/MotionForge/actions/runs/49449597114). Its [packaging script](https://github.com/KBRDevUz/MotionForge/blob/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b/tools/release/package-windows.ps1) copies `THIRD_PARTY_NOTICES.md`, the repository's `LICENSES` directory and matching immediate `LICENSE`, `COPYING` and `NOTICE` files from seven dependency source roots: Qt, OpenSSL, FFmpeg, x264, libzip, OpenAL and Zstandard. The script fails if any of those roots yields no matching text. This is evidence of a notice-delivery step, not evidence that the notice set is complete or matches every linked component.

Those copy rules do not recursively collect Qt's individual third-party license files, copy the TinyBVH header's complete MIT notice, or deliver dependency source archives and application relinking objects. Any separately supplied corresponding source, relinking materials and additional notices must be identified and verified. The [package verifier](https://github.com/KBRDevUz/MotionForge/blob/894de2ffdbb1d0ee5aee5dfae611be447c2d9f3b/tools/release/verify-windows-package.py) checks required files, executable architecture, icon resources and hashes; it does not audit legal sufficiency. This is a review of the exact packaging rules and their successful execution, not a claim to have completed a legal inventory of every byte in the artifact.

Including all eight audit documents and `AGENTS.md` in a subsequent release package makes the findings and development instructions accessible. That documentation delivery is distinct from delivery of complete applicable notices, corresponding source or relinking materials, and does not change the permissions established by this audit.

### Outstanding evidence

The following are release-blocking evidence gaps for claiming a legally cleared public or commercial distribution. Some apply to the executable, some to a source repository or developer bundle, and some to both.

| Gate | Evidence required before calling it cleared |
| --- | --- |
| **Inherited application rights** | Exact scope of the historical MIT grant for retained material, plus valid grants covering later Mine-imator 2.x, MI SU and other contributors' work; authority to distribute the combined application and source; and resolution of the inherited installer EULA's applicability and compatibility with other applicable terms. |
| **Binary/source identity** | Hashes, actual versions, compiler/configuration records, source revisions, patches, dependency selections and reproducible or otherwise verifiable provenance for each supplied binary/library. |
| **GPL/LGPL fulfillment and compatibility** | An actual applicable license route; complete corresponding source/build information; required relinkable code/materials and permissions; applicable installation information; and a compatibility review covering the combined work. A license label or download link alone is insufficient. |
| **Shader derivation and notices** | Exact adapted revisions, retained full notices, modification statements, and resolution of LearnOpenGL/reference-code permissions where protected expression was used. |
| **Assets, fonts and trademarks** | Per-asset rights/provenance, Minecraft pack content/permissions, font notice/modification checks, and authorized branding/artwork use. Render permissions and asset redistribution permissions must be assessed separately. |
| **Build/developer tools and runtimes** | Jom, Shady, prebuilt CppGen, legacy DLLs, Microsoft runtime and each platform's bundled libraries: exact terms, source correspondence where required, and redistributable eligibility. |
| **Adapter contribution provenance** | Source references, comparison and contributor permission sufficient to distinguish independently implemented compatibility from copied third-party code; separate rights in test/content assets. |
| **Final package evidence** | An inventory of the exact deliverable, its complete applicable licenses/notices, source/relinking delivery mechanism and supporting records. A successful compile, smoke test, package hash or CI artifact proves none of these permissions by itself. |

The audit has added factual attribution while preserving existing notices. It has **not** granted missing permissions, elected a new license for the project, asserted sole MotionForge ownership of inherited work, certified a final legal notice bundle, or resolved the evidence gaps above. A repository owner's decision to publish a tag or release does not change these licensing findings.

## Alpha.6 follow-up (2026-12-16)

The Alpha.4 and Alpha.5 binary packaging gates are complete, but this does not establish inherited-source or bundled dependency redistribution rights. No new author authorization, exact dependency provenance, source-to-binary correspondence or static-link relinking materials have been supplied in this development review. The legal/distribution checklist therefore remains open; do not mark it complete based on the existence of a public release or a successful technical build. Preserve notices and obtain the applicable upstream grants and compliance materials before wider distribution or commercial use.

### Follow-up: notice delivery and release gate

The draft now includes `LICENSES/TinyBVH-MIT.txt`, copied verbatim from the vendored `tiny_bvh.h` header; package verification requires that file. The packaging script additionally collects available QtBase third-party license/attribution files under their source-relative paths and warns when the full source tree is missing from a cache restore. These are implementation changes, not proof of a complete final package; cached Qt sources may still be incomplete. No inherited author grant or corresponding-source/relinking evidence has been provided. All unresolved rights, provenance, source delivery and distribution gates above remain open. Do not mark licensing complete or imply release clearance.
