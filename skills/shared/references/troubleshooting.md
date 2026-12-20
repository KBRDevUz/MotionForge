# Native scene troubleshooting — isolate, repair, verify

Work on a duplicate, preserve original source assets, find the observable failing step. Never delete user projects, logs or textures to conceal a problem.

| Symptom | Inspect | Repair and acceptance |
|---|---|---|
| New project or modal black screen | Native log, graphics backend, actual active vs Work Camera, framebuffer/context, resource load, camera clipping/opacity/lighting | Reproduce in minimal project and modal open/close; correct camera/resources, test native renderer and reopen. Black due to deliberate fade is not bug. |
| White/missing texture | Import report, exact resource path/UUID/atlas and actual decoded image, filename collisions | Relink specific genuine texture; preserve healthy assets, alpha/UV. Inspect same material before/after in viewport and final frame. |
| Invisible/reversed block faces | Face winding, culling, normals, coordinate conversion, negative scale, opacity and backfaces | Fix source geometry/known transform, don't globally disable culling to hide incorrect model. Test front/back/side and mirrored tree/door. |
| Text is rectangle/blank | Native text object, font resource and glyphs, UTF-8, alpha and active camera | Relink actual licensed font, verify glyphs in final resolution. |
| Player omitted | Track visibility, parent/lock/template/resource, model/skin IDs, scale/pose and shot framing | Resolve native model exactly and verify active camera at all cuts. |
| Animation ends halfway | Source keys/clip duration/start/FPS, project tempo, import report, timeline length/export region | Check source last key, correct time mapping, resample only supported curves, test first-to-last video. |
| Jump at camera cut | Active camera ID/shot range, transform interpolation, parent, order and overlap | Use intentional hard cut/continuous camera move, non-overlapping [start,end), correct boundary and FOV. |
| Wrong camera after Prisma import | Source basis/handedness, local/world parent, quaternion, aspect/FOV | Compare source landmarks and source screenshots; use converter mapping; don't rotate all camera axes blindly. |
| Body in table / feet sliding | Pivot, collision space, root timing, planted foot pose/target | Adjust native pose/contact, shorten reach or step. Check front/side and actual render. |
| Bone/IK rotates wrong | Bind pose, local axes, joint length, pole, target parent, constraints, correct track | Capture rest pose, test one chain and switch FK/IK, then Save/Load/Undo. Don't claim arbitrary skin deformation. |
| Bend tool inactive | Actual model part bend support and pivot, track inheritance/lock, channel bounds | Use supported part/settings, verify bend range and mesh result; don't invent a bend key for unsupported geometry. |
| Snow in house/behind roof | Native weather seed/domain/wind, actual collision geometry and cover mode | Test roof/overhang at fixed frame, gentle custom wind, verify slanted path and landing. Report actual collision limit. |
| Fog flat/unnatural | Physical fog/show, depth and color settings, actual near/mid/far composition | Set depth/height/size with actual UI, test renderer against layers, don't use flat overlay. |
| Chat steals keys / AI cannot edit | Focus, selected unlocked/attached track, supported channel, review approval | Close panel/restore viewport focus, read actual selection and tool schema, approve only intended batch; never bypass lock. |
| Material Studio failed | Map path/format, opacity, image limits, alpha, preview vs actual object | Fix specific material, same texture path, test full scene then save. |
| Export movie error | Data/log.txt, encoder code, missing sound, permissions, file lock, resolution/backend | Use short sample; isolate still vs movie/audio, fix cause, then rerender. |
| Slow/unstable render | Heavy textures, huge world, light/shadow settings, memory, output disk | Crop and optimize existing assets, decrease samples/preview temporarily, measure impact; preserve requested final quality and source. |
| Broken reopening | Relative paths, duplicate IDs, unapproved format version, missing font/media, project temp dirs | Restore original, validate project/manifest, Save As and reopen from another folder. |

## Debug evidence
Record actual app build, project filename (not public private path), renderer/backend, shot/frame, selected track and effect, original vs observed behavior, log excerpt and exact repair. Use small repro and regression check. Do not call a generated screenshot a render or a source test real editor acceptance.
