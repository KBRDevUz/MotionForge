# MotionForge Native Plugin SDK 5 format — compatibility reference

> **SDK 6.0.0 current workflow:** Package structure and native ABI v1 remain compatible; current CLI scaffolds manifest/API 6, not SDK 5. See [CLI reference](https://github.com/KBRDevUz/MotionForgee/tree/main/docs/cli), [new native manifest](sdk/native-manifest-v6.schema.json) and [provider guide](https://github.com/KBRDevUz/MotionForgee/tree/main/docs/providers). SDK 5 manifest is a compatibility contract only. No SDK 6-compatible published Windows binary has been verified.


See [SDK 6 platform draft](sdk-platform-v6.md) for current manifest extensions, dependency resolution, provider selection, version history and CLI templates. The ABI and package layout below remain applicable.

SDK 5 separates executable plugins from settings. The marketplace registry is discovery metadata, not a scripting language. The host uses the same native action validators and per-project pins as the earlier SDK.

| Format | Content | Marketplace asset |
|---|---|---|
| `.mfplugin` (SDK 5) | Signed ZIP32 STORE archive with Windows x64 native DLL, optional DLL modules and resources (EXE worker also supported) | `motionforge-plugin.mfplugin` |
| `.mfsettings` (SDK 5) | UTF-8 JSON with schema/API 5, kind editor-extensions, static preset/command contributions only | `motionforge-plugin.mfsettings` |
| Legacy SDK 1–4 | Existing JSON files and bounded VM code remain readable | Existing legacy asset names |

## Package tree
```
AdvancedEditor.mfplugin (ZIP file, not a directory)
├── manifest.json
├── signature.mf
├── binaries/
│   ├── plugin.dll
│   └── modules/
│       ├── editor.dll
│       ├── renderer.dll
│       └── importer.dll
├── dependencies/
│   ├── physics.dll
│   └── graphics.dll
├── resources/
│   ├── icons/
│   ├── textures/
│   ├── shaders/
│   ├── fonts/
│   └── assets/
├── ui/
│   ├── layouts/
│   ├── themes/
│   └── localization/
├── schemas/
│   ├── project-schema.json
│   └── settings-schema.json
├── migrations/
│   └── 1.0.0-to-1.1.0.json
├── presets/
├── locales/
├── LICENSE
└── README.md
```

Required entries: manifest, signature, exactly one of plugin.dll (default) or plugin.exe (legacy/optional), LICENSE and README. All other directories/files are optional. The CLI scaffolds directories; empty directories are not stored in ZIP. Do not rename a ZIP produced by a generic archiver; use the canonical CLI packager. ZIP32 STORE only, no compression, data descriptors, symlinks, extra fields, comments, directory entries, absolute paths or traversal. Limit 64 MiB/archive, 512 files, 32 MiB/file; manifest 64 KiB and signature 256 KiB. Archive filenames are ASCII and case-insensitively unique. PE headers identify x64 executable versus x64 DLL; validation does not prove that the binary is safe or actually runnable.

## CLI

From the application repository:
```sh
npm install -g ./tools/mfplugin-cli
mfplugin create MyPlugin --language cpp --id publisher.myplugin
cd MyPlugin
mfplugin build
mfplugin validate
mfplugin keygen
mfplugin package
mfplugin validate motionforge-plugin.mfplugin
mfplugin install motionforge-plugin.mfplugin --host "C:/Program Files/MotionForge/MotionForge.exe"
```

Node.js 18+; no npm runtime dependencies. Native Windows build needs the x64 MSVC Developer Command Prompt (cl) or a configured MinGW-w64 x64 compiler. `--compiler` selects a GCC-compatible compiler; `--cmake` invokes your own CMake project. Windows x64 is the only product target; a standalone ABI harness can test the protocol without creating a release asset. Add advanced modules with your own build system. `mfplugin keygen` generates an ECDSA P-256 publisher key under .mfkeys/; store a secure backup and never publish it. A package requires the private key, but the key is not archived. `mfplugin package --output ... --key ...` selects paths. Use a new version for updates; `mfplugin update motionforge-plugin.mfplugin --host ...` opens the same reviewed host installer with a new signed package. Host refuses equal/downgraded versions and changed repository/key/kind for an existing ID. Install and update do not execute the worker. The installer must be approved in MotionForge. `mfplugin validate file.mfsettings` also validates SDK 5 static packs.

## Native manifest and protocol

Manifest schema/API 5; kind native-plugin, ID publisher.plugin, semver X.Y.Z, name, author, description, unique capabilities, runtime and 1–32 actions. Runtime is:
```json
{"engine":"native-dll-v1","entry":"binaries/plugin.dll","platform":"windows-x64","protocol":1}
```
Actions use the same metadata as SDK 4 runtime actions, except no module property. The DLL handles action IDs via the exported C ABI function mfplugin_run_v1. An optional legacy EXE worker uses native-worker-v1 and binaries/plugin.exe (choose --entry exe when creating a project). Targets: camera, timeline, camera-effect, material, light, environment, physics, render, audio, UI, particle and tool. Clip metadata specifies channels and transition; camera effects also specify effect. UI specifies base/density/shortcuts and particle specifies particle_mode. See [channels.json](sdk/channels.json) and [SDK 4 actions](plugin-runtime.md). There is no direct editor process pointer, arbitrary API invocation or raw GPU device.

Request/stdin:
```text
MFW1
action inspect-frame
context project.frame 42
end
```
Response/stdout:
```text
MFW1
report 42
end
```
Other allowed response records: `field name value` for profiles; `frame offset value ...` for clips; `report number` for tools only. Limits: 128 KiB response, 128 frame rows, 32 fields, finite numbers in ±10^12. Use dot-decimal ASCII, no debug text on stdout/stderr, terminate with end. Context contains only whitelisted numeric editor snapshot (see runtime.json). MotionForge validates the output against declared action and existing host channel rules, then reviews scene edits with the user before application. The C++ header `sdk/mfplugin.hpp` implements the wire format; `sdk/mfplugin_abi.h` defines the C ABI:
```c
int32_t mfplugin_run_v1(const char* request, size_t request_len,
                       char* response, size_t response_capacity, size_t* response_len);
```
The host owns every buffer. Return zero on success, nonzero on failure, and do not retain pointers or throw across the ABI. A trusted built-in MotionForgePluginHost.exe is staged from the app installation and launches inside the existing AppContainer/job before loading plugin.dll; the archive cannot supply this host. It uses restricted DLL search directories for binaries/modules and dependencies, with no main-editor DLL loading. The EXE variant retains stdin/stdout protocol compatibility. Any compiler/language (Rust, C#, C++, Zig, Go etc.) capable of producing a Windows x64 DLL with this C ABI (or self-contained EXE worker) and communicating over MFW1 can implement the protocol; only C++ scaffolding/build is currently shipped or tested. Python/JS source alone cannot be installed as a native worker. Optional dependency DLLs are worker-local libraries; no editor LoadLibrary. Use explicit paths under the staged package for dependencies. Do not assume libraries or resources are automatically loaded by the host.

## Signature and trust

signature.mf is a JSON envelope with schema 1, algorithm ECDSA-P256-SHA256, public_key (64-byte raw x||y, lowercase hex), payload (base64 of exact UTF-8 JSON), signature (64-byte IEEE P1363 r||s hex). The signed payload lists schema, ID, version and every archive file except signature.mf as ordered path, size and SHA-256. Host compares every record and verifies using Windows CNG. Registry pins the SHA-256 of the raw public key plus whole-archive SHA-256. A valid self-signed envelope proves possession of that key and package integrity, not the real-world identity or safety of a publisher. No automatic execution or key rotation.

Native action execution is Windows x64 AppContainer-based (no network capability requested), staged read/execute package ACL, explicit stdin/stdout handle list, minimal environment, 1-process job quota, 256 MiB memory, 5s wall-clock and bounded output. No unrestricted process fallback. AppContainer is an OS isolation boundary, not a guarantee against all vulnerabilities; signed binaries remain third-party code. Native worker is not exposed as background/tick/global UI code and must be enabled in the project with exact version/hash pin. Existing SDK 4 bounded image-output provider remains available; SDK 6 adds native RGB output and editable particle-emitter providers; native GPU renderer replacement, custom UI layouts/widgets, importer registration, schema migrations and AI/network services are **future host APIs**. Their package directories may store worker resources, but are not applied automatically.

## Marketplace publication

Create your own public GitHub repository with source/docs/license. Publish the release asset at tag vX.Y.Z. Generate reviewed metadata:
```sh
mfplugin registry-entry motionforge-plugin.mfplugin --repository OWNER/REPO --keywords "editor,camera"
```
For settings, add --name, --author and --description. Fork [MotionForgee](https://github.com/KBRDevUz/MotionForgee), add the real entry to docs/api/plugin.json and submit a pull request. GitHub Pages registry is queried on opening Marketplace and submitting Search/Refresh. Search covers names, IDs, authors, bios and keywords; exact matches rank first, and tokens of four or more characters tolerate a single insertion, deletion or substitution. Editor retrieves exact GitHub release asset, verifies hashes and package, displays publisher info and requests installation approval. Updates use new version/tag/digest and same publisher key. Registry is curated, not a crawl of all GitHub repositories.

## Verification state

Standalone CLI tests, real Linux developer C++ shared-library ABI and IPC, archive/PE-header validation, signature/tampering/path checks and C++ parser tests are run separately. No synthetic PE fixture is a real executable. Windows host compilation, AppContainer token/ACL/timeout negative tests, actual DX11/OpenGL scene integration, project save/reopen and end-to-end installed worker actions must pass on Windows before activation in a release. This is a draft; no release claim.

### CLI defaults

`mfplugin create MyPlugin --language cpp` creates a DLL project. Run install/update in the project directory without a file argument to select motionforge-plugin.mfplugin (host path is still required via --host or MOTIONFORGE_EXE). The Windows host must be included in Setup and portable ZIP by the normal CMake install step. Windows integration and isolation remain unverified.
