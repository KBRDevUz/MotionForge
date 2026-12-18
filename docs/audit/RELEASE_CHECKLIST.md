# Release checklist — NO STABLE RELEASE
Last published tag v0.1.0-alpha.15. This branch follows PR #41, Alpha 16 candidate. No tag or release artifact is created. Gate is conjunction of every mandatory acceptance result; any FAIL, BLOCKED or NOT RUN forbids stable release.

| Mandatory gate | Status |
|---|---|
| Source inventory/targeted audit | BLOCKED — targeted subset only |
| Focused C++ rig + parser | PASS (component only) |
| Qt/provider/physics/Prisma isolated CI | first run FAIL (Qt review assertion); rerun required |
| Windows x64 full compile, clean start and actual binary | NOT RUN |
| Native DX11 and OpenGL, all render modes, nonblack screenshots | NOT RUN |
| Original imports, frame/texture/audio/camera fidelity, save/reopen | BLOCKED |
| Real provider end-to-end, privacy, engine approval and undo | BLOCKED |
| Full settings, all rig/bone/weight/cloth/physics integration | BLOCKED |
| UI accessibility, multi-DPI, installer/update/repair/uninstall | NOT RUN |
| 10k actions/renders multi-hardware and 72-hour soak | NOT RUN |
| Windows release packages, dependency manifest, SHA256 | N/A — not produced |

Only after all gates pass, create version-appropriate tag/release, signed/distributable EXE and Setup/Uninstall/Repair, checksums and actual evidence. Existing publishing workflows untouched.
