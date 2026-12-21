# Native rigging, performance va animation production

## Rig selection va bind pose
- Select actual model from the library. Slim character (3-pixel arms) and standard player (4-pixel arms) are different; use the same skin, UV layers, proportion and clothing throughout film. Minecraft scale = 16 world units per block; use stock geometry instead of building approximate bodies.
- Inspect neutral pose in front/side/rear views and confirm root, torso, head, arms and legs. Quadrupeds require four independent legs, neck and optional tail; Creeper, Zombie, Skeleton and custom models have different part trees and motion intent. Preserve exact local transforms and model part names.
- Native Inspector/rig controls: select model/part, expand or collapse only needed hierarchy, identify existing bones and rest pose. Create bones only for needed hierarchy, check parent acyclicity and mirrored pivot axes. A bone core test is not proof of skinned mesh deformation.
- For rigid Minecraft models, attach rigid body parts to bones instead of forcing a skinned mesh. For imported genuine skinned mesh, inspect skin weights per vertex, influence count/normalization and bind matrices; use Weight Painting only if target build exposes a working workspace for that asset. Record unsupported features rather than inventing a control.
- Before editing pivots or skeleton, Save As; capture bind/rest pose. Parent with preserve-world transform; test local rotation around joints. Change one part at a time, do not alter skin dimensions to fix pose.
- For facial/ear rigs load owner's original catalog (`docs/ai/CHARACTER_RIGS.md`). Keep hidden controllers, mouth-sheet mapping, textures, credits, corresponding .miobject/.mimodel. Parent to head, verify neutral/blink/eyes left/right/up/down and mouth positions. Do not create another face rig when supplied rig works.

## IK/FK and constraints
1. Test FK joint rotations in the neutral rig. For IK choose actual end effector and chain, correct pole direction, chain length compatible with the skeleton; restrict joint limits to plausible range.
2. Set target in a visible workspace, move along each axis separately and check model follows. Test reachable, near-full extension, too-far and near-root poses. Pole must resolve stable knee/elbow facing; avoid collinear pole/chain direction.
3. Match FK to current IK pose before switching or match IK target to FK pose; keyframe blend (0–1 where supported) without popping. Never force target through the model; inspect bends and body interaction. Use native bend and IK channel capability list, do not guess.
4. Keep contacts planted: foot/hand target fixed in world for contact interval; animate root and joint chain appropriately. If no verified IK workspace, manually author FK/contact poses and disclose.
5. Mirror limbs by actual local axes, not naive negation of entire transform; ensure correct names, winding and handedness. Test mirrored versions.
6. Play, scrub backwards, Save/Load and Undo/Redo; verify renderer and Inspector state. Do not claim automatic weight generation, normalize smooth mirror or cloth support for a given model without exercising it.

## Acting and walk cycle
Blocking → spline/easing → polish. Action first, detail second.
- **Idle:** feet stable; small chest/head adjustments, gentle gaze, slight asymmetric shoulders. Avoid synchronized repetitive limb looping.
- **Sit:** seat height measured from character hip; thighs approach seat, shoes clear floor; pelvis moves back/down; head looks natural. Check table, chair, hand and body collision front/side/overhead. For standing, shift torso over feet, plant them, lift root with coordinated hip/knee extension, pause to settle.
- **Walk:** establish contact L/R, down, passing, up, next contact; use opposite arm swing, restrained torso sway and smooth head motion. Measure stride length and contact time. Match root travel per cycle to stride; avoid visible foot sliding.
- **Run:** shorter contact and brief aerial phase; larger arm swing with lower center, lean in direction, root speed consistent with cycle. Animate ramp-in/out, not jump-cut acceleration.
- **Native Auto Walk / Run:** Command Palette Ctrl+Shift+P → Auto Walk / Run; use compatible installed or registered .miframes clip and actual selected unlocked model. Choose heading, root displacement; only insert into empty interval. It is not terrain-adaptive IK: test planted feet and slope; manually adjust contact/target where needed.
- **Head look:** establish gaze target, eyes first if rig supports, head follows, torso follows only if necessary. Hold before reacting; move at different times rather than moving all channels together.
- **Door:** separate door track/hinge pivot with frame; character stops at arm reach; hand reaches handle, turn hinge versus sliding panel, hold/step through, release, door closes. Check arm does not pass wall or handle and hinge rotation respects orientation.
- **Dialogue:** use licensed/original audio, align mouth change to syllable landmarks using existing face rig. Add breath/eye movement; verify actual movie audio synchronization at start/end. Do not claim lip sync from a static mouth loop.
- **Secondary motion:** hair, cloth and chains should follow lead body movement with delayed overshoot and damping; use native physics controls if supported on the selected object. Else authored FK keys remain legitimate. Keep cloth/chain out of body, test collision and final pose.

## Physics and bake
Only enable physics for explicitly chosen objects. Set realistic scale before mass, gravity, collider, stiffness/damping/wind. Keep solver step, collision shape and bake range consistent. Run short low-complexity test (drop onto solid surface, swing, contact); high speed and thin colliders can tunnel. Use available native physics baker to produce editable keys; do not overwrite existing occupied animation unnoticed. If simulation depends on sequential time, bake before rendering and verify reverse seek vs forward playback. Hair/cloth/chain component kernel availability does not prove that the specific editor workspace supports them. Preserve user control and undo.

## Keyframe timing example
At project tempo 30, a 2-second stand occurs over positions 0–60. Breakdown at 12 (lean), 28 (hips lift), 48 (standing almost), 60 (settled). Mark these as timing suggestions, use measured poses for the actual model. A 24-tempo project uses 0, 9.6, 22.4, 38.4, 48. Output 60 FPS samples between the authored positions; it does not require a 60-tempo project. Maintain precision of importer-derived timings, while new Lumi-authored key edits respect approved 0.1 increments.

## Acceptance
- Neutral and extreme poses, both mirrored limbs, foot and hand contacts, no clipping.
- First/middle/last of every loop and transitions; no loop jump.
- Real track hierarchy, actual viewport selection, material/UV consistency, Save As/reopen, Undo/Redo.
- Render representative frames in Windows MotionForge, compare silhouettes and contact to viewport, then full sequence.

## Alpha 17 Weight Painting — actual native workspace
- On an editable model containing original expanded skinned-mesh geometry, Inspector → Rigging → **Weight Painting**, or Ctrl+Shift+P → Weight Painting. Select the exact mesh instance. Rigid/stock parts have no vertex weights; do not fabricate them.
- Search the real joint list. Bind/Posed mode changes the actual geometry preview using the existing joint matrices. Orbit by right drag, pan by middle drag, zoom with wheel, F fits when the preview has focus. Use Add, Subtract, Erase or Smooth with radius and strength. Paint Through explicitly allows hidden vertices; leave off unless intended.
- Automatic weights assigns up to four nearest bind-pivot influences. This is a starting point, not anatomical or geodesic skinning. Inspect shoulders/elbows and separate layers under extreme poses; correct the actual weights manually. Normalize all; use explicit target joint, mirror axis and plane for matching bind-space vertices. Unmatched mirror vertices stay unchanged.
- Local Undo/Redo affects only the preview. Apply weights creates a single scene-level reversible change. Cancel does not alter the model. Reset saved skin weights restores the imported source for the selected instance; it does not delete the model. Source fingerprint mismatch means the original geometry/UV/joint/bind data changed; re-import or explicitly reset before editing.
- Brush size, strength, mode, through-surface and view preferences reopen from native settings. Reset brush restores only controls, not weights.
- The MFW1 override is generated by MotionForge and bound to the source fingerprint. Do not invent its Base64 payload, paint weights in arbitrary project JSON, or reuse it on another source. Keep the original asset alongside its project.
- Current workspace limits: 120,000 expanded triangle corners, 4,096 source joints, four influences per corner. Test in actual app with Save As/reopen, joint motion, viewport, native render and Undo/Redo. A Qt component fixture alone does not establish Windows editor acceptance.

## Alpha 17 Secondary Motion Studio — track bake, not soft-mesh cloth
- Enable **Between unlinked particles** if overlapping hair strands, a folded chain or cloth-grid points must separate. Choose a positive radius; direct stretch-link neighbors are excluded to preserve the original distances. This is discrete sphere-vs-sphere self-contact, not swept triangle cloth self-collision. Large selections with high substep/iteration counts can exceed the bake budget; reduce those settings.
- Select 2–128 unlocked root scene-object tracks in timeline order, all with editable direct position channels. Open Inspector → Physics → Secondary Motion Studio, or Command Palette when selection is compatible.
- Chain: first selected track pins the chain; subsequent selected tracks follow it. Hair: specify independent strands; first row lists the animated scalp anchors, remaining rows list corresponding strand segments in the same column order. Cloth: select a row-major grid of separate track origins and specify number of columns. The first row is pinned; structural, shear and second-neighbor bending links connect the grid. Do not claim this is skinned cloth deformation or automatic angular rigging.
- Set bake frame count, gravity scale, wind X/Y/Z acceleration, damping per substep, stretch/bend stiffness, particle radius, friction, ground collision, static scene bounds, iteration and substep count. Static collision uses enabled, nonanimated root collider bounds; it is not arbitrary animated mesh collision. Hair strands are independent rather than pulling each other laterally.
- At most 4,096 track/frame samples. Coincident linked origins and unsupported drivers are errors. Start from the exact playhead. Native action samples the anchor animation, bakes dynamic translation tracks to ordinary timeline keys, preserves anchor tracks and merges existing fractional/out-of-range keys; Ctrl+Z restores the original key state.
- Mode settings persist independently and Reset settings restores defaults. Verify dynamic tracks and collisions in viewport, then render the same baked timeline in Windows MotionForge. Without visible native run evidence, do not mark editor/render parity as verified.

## Character attachments and facial motion (Alpha 17)
Use the installed original preset catalog and Character Studio before authoring a face or ears from scratch. Select an unlocked Head or its unique root; choose Attach to selected head. Then select the imported attachment group, use Character Motion to add a supported editable clip at the playhead. For AI, follow the exact reviewed compact commands and catalog capability flags in [Character Rigs](../../../docs/ai/CHARACTER_RIGS.md). Never invent a preset, source texture, target ID, mouth-slot art, or unsupported control. Append after the affected controls’ latest authored key; check the actual Windows viewport, head turns, and both side views before calling the rig complete.
