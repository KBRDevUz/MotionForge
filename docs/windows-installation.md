# Windows installation and file opening

MotionForge has two Windows x64 distribution paths: the portable ZIP and a separate `MotionForge-<version>-windows-x64-Setup.exe`. The installer packages the same verified application payload. It does not replace the ZIP used by the existing updater.

## Installing a version

Setup installs for the current Windows account and does not request administrator access. Its default destination is `%LOCALAPPDATA%\Programs\MotionForge\<version>`. Choose a new or empty folder. Setup refuses an occupied destination and keeps existing installations separate. An already registered installation of the same version must be uninstalled before reinstalling that version; a portable copy remains another option.

A Start menu entry identifies the installed version. A desktop shortcut and all file associations are optional and unchecked initially. The installer does not automatically migrate projects or settings from an older installation. Keep the older folder and open existing projects from their current locations; the separate application updater has its own documented migration process.

## Optional Open with entries

| Setup option | Extensions |
| --- | --- |
| Native and legacy files | `.miproject`, `.mproj`, `.miobject`, `.mani`, `.mimodel` |
| Prisma3D files | `.prisma`, `.proj`, `.pobject`, `.pclip` |
| Blockbench models | `.bbmodel` |

These options add MotionForge to **Open with** and register its capabilities for the current user. They do not change an existing default application or the Windows `UserChoice` setting. In particular, `.proj` is shared by other tools and remains under the user's control. Generic `.zip` and `.json` files are not registered. Choose a default through Windows if desired.

Each installed version has its own registration identifier. Uninstalling one version removes its own entries, without deleting another application's entries or another MotionForge version's handler.

The shell command is `"<installation>\MotionForge.exe" --open "%1"`. The application reads Qt's parsed Unicode argument list, accepts one supported existing file, and waits for editor initialization before routing it through the normal project-open or asset-import workflow. Project formats open as projects; model/object/clip formats use the asset importer. An explicit shell file launch skips the automatic recovery chooser; manual recovery remains available in Settings. File association support does not expand the importers' format or feature compatibility.

## Uninstalling

Run `Uninstall.exe` in the installed folder, use its Start menu entry, or use Windows **Installed apps**. `Uninstall.exe` is a small launcher for the generated `unins000.exe` in the same installation. Keep both files until uninstalling.

Uninstall removes that version's runtime files, documentation, shortcuts and selected association entries. It retains the complete `Projects`, `Data`, `Skins`, `Packs`, `Particles` and `Schematics` folders, including changed bundled files and files created after installation. The per-user recovery store is outside the installation and is not removed. This deliberately leaves some bundled assets in place alongside user data. Remove retained folders manually only after checking and moving the projects and assets you need.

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

Inno Setup is developed by Jordan Russell and Martijn Laan. MotionForge uses its compiler and generated uninstaller without changing their existing notices. See the [Inno Setup project and license](https://github.com/jrsoftware/issrc/blob/main/license.txt), [per-user installation documentation](https://jrsoftware.org/ishelp/topic_setup_privilegesrequired.htm), [file preservation flags](https://jrsoftware.org/ishelp/topic_filessection.htm), [Microsoft's Open with registration guidance](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-include-an-application-on-the-open-with-dialog-box), and the [Windows runner software inventory](https://github.com/actions/runner-images/blob/main/images/windows/Windows2022-Readme.md). Existing MotionForge and dependency licensing requirements remain unchanged.
