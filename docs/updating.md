# MotionForge updates

MotionForge checks releases from **[KBRDevUz/MotionForge](https://github.com/KBRDevUz/MotionForge/releases)** through **Settings → Program → Updates (Stable / Beta)**. Automatic installation is available for Windows x64. The running executable is not overwritten by the application. Registered installs hand off to verified Windows Setup; portable copies still use the separate-folder updater.

## Channels and checks

New installations default to **Beta** while MotionForge is in alpha; existing saved channel preferences are respected. **Stable** offers ordinary releases. **Beta** includes ordinary releases and prereleases, including alpha, beta and release-candidate builds. Versions are compared using semantic-version precedence; `0.2.0-beta.1` follows `0.1.0`, and `0.2.0` follows `0.2.0-beta.1`. Switching from Beta to Stable does not downgrade an installed version.

Choose **Check for updates** to query GitHub. A release is offered only when it is newer than the installed version and includes both the expected Windows archive and its update manifest. Drafts, invalid versions, incomplete releases and releases for other platforms are ignored. A GitHub access failure is displayed as an error, never as an up-to-date result.

Startup checks are **off by default**. If enabled, MotionForge checks shortly after startup, at most once in twelve hours. These checks notify the user; they do not download, install, restart or close a project. Startup failures remain quiet, and a manual check displays actionable errors. Startup notices are skipped while another application dialog or blocking operation is active.

The release list is bounded to ten pages of one hundred releases. If that limit is exhausted, the updater asks the user to check the release page rather than claiming it examined every release.

## Private repository access

The official repository is currently public, so no token is required for release checks and downloads. A saved token rejected with HTTP 401, 404 or permission-related HTTP 403 is retried once anonymously. Anonymous asset transfers use the official public release download URL; authorization remains limited to the repository API. GitHub API rate limiting and a genuine HTTP 404 are reported distinctly. If the repository ever becomes private, GitHub may return `404` without a suitable credential. In the update window, enter a personal token restricted to **KBRDevUz/MotionForge**, with **Contents: read** permission. The updater does not need repository write permission. Token creation and access requirements are documented in [GitHub's release-asset API reference](https://docs.github.com/en/rest/releases/assets).

The token field is masked. Checking a release can use the entered token for the current session. **Save access setting** with **Remember in Windows Credential Manager** stores it under the current Windows account, using the credential target `MotionForge/GitHub/KBRDevUz/MotionForge`. Without Remember, the token remains in memory for that session; saving this choice removes any previously remembered credential. **Forget token** removes both the saved credential and the current session value. Other operating systems support session-only tokens.

Credentials are never embedded in a release, project, log or settings file. Authorization is attached only to HTTPS API requests for this repository. Redirect requests to GitHub release storage are rebuilt without the Authorization header. HTTPS certificate verification remains enabled. The token is still a secret belonging to the user; Windows Credential Manager is the operating system's storage boundary, not a replacement for a narrowly scoped GitHub token.

Channel, startup-check preference and the most recent attempted check are stored in an atomic `updates.ini` file under Qt's application configuration directory. They are separate from portable project settings and contain no token. A preference-write error is reported in the update window.

## Installing and preserving data

Save the current project before opening Updates. Installation stays disabled while the current project has unsaved changes. Checks and release notes remain available. Close other MotionForge sessions or programs editing this installation's files before updating.

Select **Download and install update**. Registered installations download the exact Windows Setup asset after validating the release manifest and require its GitHub SHA-256 digest. Close the editor before continuing in the launched Setup; it reuses the detected install directory. Existing user data is retained. If no verified Setup digest is available, installation is refused and the release page remains available.

For portable copies, choose an existing parent folder outside the running installation. The updater creates a new `MotionForge-<version>` folder there. If that name is already occupied, it uses a unique suffix instead of replacing the folder. The selected location must have space for the new application, copied user files, a recovery snapshot and a safety margin.

The complete archive is downloaded to a temporary location and checked against the release manifest's SHA-256 and byte count. Each extracted file is then checked against the archive's installation manifest. Extraction and copying happen in a private staging directory on the destination volume. The completed directory is renamed into place only after verification, migration and the recovery report finish successfully.

Portable Windows data is handled as follows:

| Source in the previous installation | New installation behavior |
| --- | --- |
| `Data/settings.midata`, `Data/recent.midata`, `Data/key.midata` | Copy to their active locations and preserve the exact original bytes in `UpdateRecovery` |
| `Projects`, `Skins`, `Packs` | Copy user files into the corresponding folders; preserve another copy in `UpdateRecovery` |
| Other files in `Data`, `Particles`, `Schematics` | Copy files absent from the new distribution; keep new bundled files where paths overlap |
| Custom or modified files conflicting with new bundled files | Preserve the old bytes in `UpdateRecovery` and record the paths in `update-recovery.json` |
| Unmodified old bundled files | Keep the new bundled version; the old version is also included in the recovery snapshot |
| Projects and assets outside the installation | Retain their existing absolute paths; external folders are not moved or rewritten |
| Other files elsewhere in the old installation | Leave them in the retained old folder |

Every inventoried file under the six portable data folders receives a verified recovery copy, including unknown/custom `Data` files. Empty custom subdirectories are not individually migrated. Directory/file layout conflicts, links, junctions, unreadable files and unsupported paths cause installation to stop instead of following or replacing them. The old installation remains available for manual recovery.

Only known recent-project filename fields are adjusted: `Data/recent.midata`'s `list[].filename`, and the legacy `recent_files[].filename` in `Data/settings.midata`. A filename changes only when it is an absolute path under the old installation's `Projects` folder and that project was copied. Names, authors, descriptions, thumbnails, pinning and other fields are preserved. External project paths stay unchanged. If a recent-list file cannot be parsed or rewritten safely, its copied bytes stay intact and the updater reports that recent paths need manual selection.

Asset references inside project documents are not rewritten. Some projects may continue referencing an asset in the retained old folder. Keep that folder until you have opened and checked your projects in the new version. The recovery report identifies the previous installation, copied files, conflicting custom files and recent entries remapped.

During copying, file sizes, timestamps and SHA-256 checks detect ordinary concurrent changes. The source data folders are inventoried again before commit. If a file changes, a read/write fails, free space is insufficient or cancellation is requested, installation stops and the staging directory is removed. The current executable, original projects, original preferences and existing version folders are never overwritten or deleted by the updater. Close/Cancel waits for the installation worker to stop safely.

The completed update does **not** launch itself or close the running app. Open the new folder, close the previous MotionForge session when ready, then launch the new `MotionForge.exe`. Rollback means launching the executable from the retained previous folder. Changes subsequently made to the new copy of a project are not automatically synchronized back to the previous copy.

## Package contract

A release tag uses `v<semantic-version>`. The expected assets are:

- `MotionForge-<version>-windows-x64.zip`
- `update-manifest.json`

The update manifest has schema `1`, exact `version`, `tag`, `channel` (`stable` or `beta`), `platform` (`windows-x64`), `asset`, lowercase SHA-256, byte `size`, `archive_root` (`MotionForge`) and forty-character `source_commit`. Its values must agree with the selected GitHub release. GitHub asset digests are additionally checked when the API supplies them.

The ZIP contains one `MotionForge/` root and an `installation-manifest.json` with schema `1`, exact `version` and a `files` object mapping every shipped relative file path to its lowercase SHA-256. The installation manifest itself is excluded from that mapping. The archive checksum protects the whole manifest. Required runtime files, the packaged `VERSION`, and the executable's Windows x64 PE headers are checked before migration.

Unsafe paths, traversal, reserved Windows names, case/Unicode collisions, file/directory collisions, symlinks, reparse points, special file types and encrypted entries are rejected. Limits are 2 GiB compressed, 4 GiB expanded, 100,000 archive entries, 64 GiB inventoried portable user data and 100,000 user files. A larger installation requires a manual update that retains the original folder.

These checks detect damaged downloads and mismatched packages. They rely on HTTPS, GitHub repository access and the repository's release integrity; this implementation does not add a separate Authenticode or offline publisher signature. A publisher or repository compromise can replace both an archive and its checksum.

## Implementation and validation

The GML bridge functions are `motionforge_updates_open(bool projectSaved)` and `motionforge_updates_startup()`. Headless sessions return before any dialog is allocated. Qt network operations are asynchronous, redirects are explicit and bounded, transfers have idle and total deadlines, and extraction/copying runs on a cancellable worker thread.

`tools/updater/test_updater.cpp` exercises semantic versions, channel selection, repository authorization URLs, release and manifest validation, archive attacks, recovery copies, source preservation, active recent-list migration, Unicode paths, conflicting destinations, cancellation and source changes. These native tests do not substitute for testing a private GitHub token and Credential Manager on a real Windows account. The Windows build validates native integration; live authenticated update behavior requires a later compatible release to be available.
