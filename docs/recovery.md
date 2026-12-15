# Project recovery

MotionForge can save recovery snapshots of changed scenes, including new projects that have never been saved. Open **Settings → Program → Recover an unsaved project...** to select a retained snapshot. After an interrupted session, the application also offers recovery on its first normal editor frame. Interactive recovery is disabled in headless benchmark sessions.

Recovery loads the scene as an **unsaved copy** in a separate working folder. Use **Save As** to choose its permanent location. The saved project file and the source asset folder are not used as the editable destination of a recovery operation.

## When snapshots are made

The existing automatic backup setting controls timed recovery snapshots. The configured interval applies while the editor is available and the current project has changes; an unsaved project no longer needs an existing project folder to qualify. A failed attempt is reported and the timer is reset so an unavailable disk does not produce a warning on every frame.

The open/import integration also requests a checkpoint before replacing or modifying the current scene. Failure to create that checkpoint stops the operation while the current scene remains open. These checkpoints provide protection for an individual operation even when timed backups are disabled.

Snapshot creation serializes the current project without clearing its unsaved flag, changing its filename, moving its assets or resetting undo history. The serializer's temporary buffer and JSON state are restored afterward. Undo history itself is not stored in a recovery file; recovery reconstructs the serialized scene.

## What is preserved

| Data | Recovery behavior |
| --- | --- |
| Native scene document | Saved as a complete `.miproject` JSON document with recovery metadata |
| Project name, objects, keyframes, resources, environment and render settings | Included through the normal native project serializer |
| Relative resource filenames | Preserved; not converted into absolute filenames |
| Textures, models, audio and other files in the project folder | Copied from their **current contents at recovery time** into a new workspace |
| Installed packs and application resources | Continue to depend on the installed resources used by the native loader |
| In-memory undo/redo stacks, UI selection and unsaved edits not represented by the project serializer | Not a complete process/session recording |

Snapshots do **not** version asset bytes each time they run. Keep the source project folder or draft workspace available. If an asset changes or is deleted after a snapshot, restoring the scene does not recover an earlier copy of that asset. Automatic recovery rejects root resource filenames that point outside the project folder; collect external assets into a normal project folder before relying on this workflow. Embedded references inside model files are not rewritten.

Recovery reduces the amount of work lost after an interruption. It does not guarantee that the latest unsaved edit or every external asset can be recovered.

## Storage and retention

The store is `<Qt GenericDataLocation>/MotionForge/Recovery` for the current operating-system user. It is separate from a versioned application installation folder.

| Subdirectory | Contents |
| --- | --- |
| `snapshots/<project-key>/` | Snapshot documents and the atomically replaced `index.json` |
| `sessions/` | Validated markers for sessions that completed a normal exit |
| `workspaces/<uuid>/` | Separate draft or recovered working folders with ownership markers |

The configured backup count is applied per project identity, bounded to 1–100 snapshots. Saved projects are grouped by filename, draft workspaces by directory, and drafts without a directory by the running session. A successfully recorded clean exit suppresses automatic recovery offers for that session; retained snapshots remain available in the manual recovery chooser. Older interrupted-session snapshots can remain available after a recovered copy has been saved.

Existing `.backupN` files are not renamed or deleted by this system. New timed snapshots use the per-user store. Workspaces and unknown files are not automatically removed by snapshot retention because they may still contain assets referenced by a scene. Do not remove a workspace until its projects and assets have been saved elsewhere and checked.

## Failure handling

Snapshot and index writes use `QSaveFile` with direct-write fallback disabled, unbuffered writes, explicit flush and size checks. The snapshot is read back and checked before publishing its index entry. Retention runs only after the new index commits successfully. It removes only previously indexed files whose recorded size and SHA-256 still match; changed or unknown files are left in place. A failed index commit can leave an unindexed new snapshot, while the previous index and recoverable files remain intact.

The normal native project save uses the same checked atomic writer. It clears the unsaved flag only after a successful write. A failed Save or Save As therefore leaves the project available for another save attempt.

Recovery validates the selected snapshot against its index and checksum before changing the current scene. It copies source files into a unique workspace, checks complete copies and their hashes, and supports cancellation during copying and verification. Cancellation or a failed copy removes only that newly created incomplete workspace. The snapshot and original files remain available.

Limits are 256 MiB per serialized scene document, 8 GiB and 20,000 entries per recovery copy, and 200 entries displayed in a chooser. Linked or special files, a filesystem root used as the source, recursive copying of the recovery store, missing source folders and unsafe resource paths stop automatic restoration. Large or unusual projects may require manual recovery. Hashes detect accidental changes; they are not a digital signature or a substitute for keeping independent backups.

## Application errors and restarting

For errors caught by the native startup or runtime handler, an interactive session with Qt initialized shows a **MotionForge — application error** dialog. It preserves the original error text and adds the application version, operating system and CPU architecture. The failed scene stops processing while the native dialog is open. See the [dialog implementation](../CppProject/ErrorDialog.cpp) and [shutdown/restart handling](../CppProject/AppHandler.cpp).

| Action | Behavior |
| --- | --- |
| **Copy details** | Copies the original error and the displayed version/platform details to the clipboard |
| **View log** | Opens the application's known local diagnostic log; reports when the path or file is unavailable |
| **Recovery folder** | Opens the current user's recovery store if it exists; use the recovery chooser after restarting to restore a snapshot |
| **Report an issue** | Opens the MotionForge GitHub issues page only when clicked; does not upload the log or submit a report automatically |
| **Restart** | Requests a new application process after the failed session finishes its shutdown work |
| **Close MotionForge** | Closes the failed session without requesting a restart |

Restart waits for the tracked worker threads to finish and then drains pending asynchronous cache writes. It starts the current executable with an **empty argument list**, so a previous `--open` request is not replayed. If launching the new process fails, a native message retains the original error details and explains that MotionForge can be opened manually.

Completed recovery snapshots remain available. The fatal-error path does **not** serialize or save the failed scene and does **not** mark the session as a clean exit. An eligible interrupted-session snapshot can therefore be offered on the next normal startup. This is not an extra snapshot of the failing moment: changes since the latest successful snapshot can be lost, and recovery still depends on the source assets described above. Errors outside the native handler, including an abrupt operating-system termination, may prevent this dialog from appearing.

The reported Prisma3D `Variant: Value() const on invalid type Integer` failure remains unresolved. The error dialog and restart path provide diagnostics and access to retained recovery data; they do not establish that the underlying `VarType` failure has been fixed.

## Developer entry points

`CppProject/Recovery/RecoveryStore.*` contains the QtCore storage and copying implementation. `CppProject/Gml/RecoveryFunc.cpp` provides the native bridge, recovery chooser and cancellable worker. `project_recovery_snapshot` performs serialization; `project_recovery_checkpoint`, `project_recovery_open`, normal project loading and exit handling integrate it with the editor.

The store can be tested independently of rendering:

```sh
cmake -S tools/recovery -B build-recovery -DCMAKE_BUILD_TYPE=Debug
cmake --build build-recovery
ctest --test-dir build-recovery --output-on-failure
```

These tests require Qt 5 Core and C++17. They cover unsaved scenes, Unicode paths, distinct workspaces, damaged indexes, lock conflicts, retention, snapshot integrity, clean-exit markers, preservation of original assets, cancellation, unsafe paths and source-size limits. On Unix, a deterministic file-size limit also forces partial writes during snapshot index publication and ordinary saves; the tests verify that the previous data survives. That fault-injection portion is skipped on other platforms.

`tools/recovery/test_project_flow.js` separately exercises the actual GML open/import/save control flow with test doubles. Native storage tests and flow tests do not replace a Windows desktop smoke test of dialogs, file permissions, Save As, imported scenes and application shutdown.

The [native error-flow checks](../tools/ui/test_error_flow.py) passed **49 focused checks** under Qt 5.15.15 with the offscreen platform. They exercise the actual dialog and theme implementation, extracted production shutdown/restart paths, real worker-thread joins, and controlled URL/process-launch boundaries. Actual Windows process spawning, the remainder of the application handler and the GPU engine are outside that focused harness.
