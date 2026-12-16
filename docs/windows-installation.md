# Windows installation and file opening

The Windows x64 packaging workflow supports a portable ZIP and a separate `MotionForge-<version>-windows-x64-Setup.exe`. The installer packages the same verified application payload. It does not replace the ZIP used by the existing updater. The installer fixture has passed on Windows; the full editor build and packaging with the complete application payload remain pending for this development update.

## Install or update

Setup installs for the current Windows account, no administrator access required. New installations default to `%LOCALAPPDATA%\Programs\MotionForge` without a version subdirectory. Product, Start menu and desktop shortcut names are MotionForge; the version is metadata and release-artifact naming only.

Setup detects the registered installation and upgrades its runtime files in place. A single legacy versioned installation is reused under its original uninstall identity to avoid conflicting uninstall logs. Multiple legacy installations require the user to choose which to keep by removing redundant registrations through their existing uninstallers (which retain user data). An unrelated nonempty directory is rejected. Portable folders are not silently treated as registered installations.

Projects, settings, custom packs, skins, particles, schematics and recovery files remain in place. Existing files within mutable portable data folders are not overwritten; runtime-owned shipped English UI language and native DLLs are refreshed. Close the editor before Setup continues. Windows 10+ x64, nominal 4 GB RAM and sufficient disk space are checked; see the README for GPU/driver and recommended hardware targets. GPU testing occurs in the native renderer, not through the installer.

## Optional Open with entries

| Setup option | Extensions |
| --- | --- |
| Native and legacy files | `.miproject`, `.mproj`, `.miobject`, `.mani`, `.mimodel` |
| Prisma3D files | `.prisma`, `.proj`, `.pobject`, `.pclip` |
| Blockbench models | `.bbmodel` |

These options add MotionForge to **Open with** and register its capabilities for the current user. They do not change an existing default application or the Windows `UserChoice` setting. In particular, `.proj` is shared by other tools and remains under the user's control. Generic `.zip` and `.json` files are not registered. Choose a default through Windows if desired.

New installations use a stable MotionForge registration. A legacy upgrade retains the old installer identity while adding the stable Open with entry. Existing unrelated application defaults are not changed.

The shell command is `"<installation>\MotionForge.exe" --open "%1"`. The application reads Qt's parsed Unicode argument list, accepts one supported existing file, and waits for editor initialization before routing it through the normal project-open or asset-import workflow. Project formats open as projects; model/object/clip formats use the asset importer. An explicit shell file launch skips the automatic recovery chooser; manual recovery remains available in Settings. File association support does not expand the importers' format or feature compatibility.

## Errors after opening a file

A caught application error can show the native MotionForge error dialog with the original details, **Copy details**, **View log**, **Recovery folder**, **Report an issue**, **Restart** and **Close MotionForge**. The log and recovery actions open local locations. The GitHub issues page opens only after **Report an issue** is clicked; logs and reports are not submitted automatically.

Restart waits for tracked workers and pending cache writes to finish, then starts the same executable with no arguments. A previous shell `--open` request is therefore not carried into the restarted process. Completed recovery snapshots are retained; the fatal-error path does not save the failed scene or mark its session clean. Changes after the latest successful snapshot can be lost. See [project recovery](recovery.md) for the restore workflow, error-handler limits and validation scope. The reported Prisma3D `VarType` failure remains unresolved.

## Uninstalling

Run `Uninstall.exe` in the installed folder, use its Start menu entry, or use Windows **Installed apps**. `Uninstall.exe` is a small launcher for the generated `unins000.exe` in the same installation. Keep both files until uninstalling.

Uninstall removes the installed runtime files, documentation, shortcuts and selected association entries. It retains the complete `Projects`, `Data`, `Skins`, `Packs`, `Particles` and `Schematics` folders, including changed bundled files and files created after installation. The per-user recovery store is outside the installation and is not removed. This deliberately leaves some bundled assets in place alongside user data. Remove retained folders manually only after checking and moving the projects and assets you need.

The portable ZIP has no installed uninstaller. Its files can be managed as a portable application; preserve user data before removing a portable folder.

## Build and validation

Build the portable package first, then run from PowerShell 7 on Windows:

```powershell
.\tools\release\package-windows.ps1
.\tools\release\build-installer.ps1
```

The second script uses MSVC and Inno Setup 6.3 or newer. It accepts `-CompilerPath` when `ISCC.exe` is not installed at a standard location. The GitHub `windows-2022` runner image currently includes Inno Setup. A small output-disabled compiler probe reads and records the loaded engine version, because `ISCC.exe` file metadata and PATH shims do not reliably identify that version. Its log is `build-installer/compiler-check.log`.

To check the installer toolchain independently while the application or Qt is still building, run:

```powershell
.\tools\release\build-installer.ps1 -FixtureOnly
```

This compiles the same uninstall launcher and runs the same isolated fixture installation/uninstallation test, then returns before reading `VERSION` or requiring a portable package. Its report is `build-installer/fixture-verification.json`; diagnostic logs remain beside that report. It does not create release files in `dist`. Running without `-FixtureOnly` retains all full-package identity, payload and installer checks.

The build compiles the uninstall launcher, tests a small isolated fixture installer, then compiles and tests the full installer. Windows smoke tests reject an occupied destination, compare every installed payload file with its source, check quoted Open with commands and unchanged defaults, and run `Uninstall.exe`. They then verify that project/data files, including a modified bundled Data file, remain intact. The tests use fresh temporary directories and refuse to touch an existing registration for the same version.

`installer-verification.json` records the result and installer checksum. `SHA256SUMS.txt` includes both installer files and the existing portable artifacts. These are packaging and installation tests; GPU rendering, live import behavior and desktop interaction are separate validation tasks.

The installer definition is `tools/release/motionforge-installer.iss`. Static checks are available through `python tools/release/test_installer_contract.py`; the QtCore command-line parser test is `tools/release/test_open_request.cpp`.

### Verified Windows fixture

On 15 December 2026, the fixture at commit [`314a51d1461b71557bb419a644266d1cd8235b84`](https://github.com/KBRDevUz/MotionForge/commit/314a51d1461b71557bb419a644266d1cd8235b84) passed in [run 49515760123, job 152441864660](https://github.com/KBRDevUz/MotionForge/actions/runs/49515760123/job/152441864660) on `windows-2022` using **Inno Setup 6.7.1**. Actual helper and Setup compilation, installation and uninstall succeeded. The test verified **8 payload files**, **10 optional file extensions** and **8 retained user-data sentinels**, including a modified bundled Data file and external recovery data. It also verified refusal of an occupied destination and preservation of existing file defaults. The [fixture evidence artifact](https://github.com/KBRDevUz/MotionForge/actions/runs/49515760123/artifacts/16865359856) contains the report and logs, subject to GitHub's artifact retention.

This was the `-FixtureOnly` path: a small test payload used the compiled helper in place of the editor executable and did not run MotionForge. The full Windows editor build and installer verification against the complete application payload remain pending. This result does not establish live import, rendering or desktop restart behavior.

Inno Setup is developed by Jordan Russell and Martijn Laan. MotionForge uses its compiler and generated uninstaller without changing their existing notices. See the [Inno Setup project and license](https://github.com/jrsoftware/issrc/blob/main/license.txt), [per-user installation documentation](https://jrsoftware.org/ishelp/topic_setup_privilegesrequired.htm), [file preservation flags](https://jrsoftware.org/ishelp/topic_filessection.htm), [Microsoft's Open with registration guidance](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-include-an-application-on-the-open-with-dialog-box), and the [Windows runner software inventory](https://github.com/actions/runner-images/blob/main/images/windows/Windows2022-Readme.md). Existing MotionForge and dependency licensing requirements remain unchanged.
