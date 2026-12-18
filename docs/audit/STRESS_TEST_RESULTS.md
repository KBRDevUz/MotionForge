# Stress tests
| Workload | Executed scope | Status |
|---|---|---|
| 10,000 two-link IK target positions | local C++ solver: root, target distance and two bone lengths checked | PASS |
| Rig math + shader/secondary-motion foundation suite | local optimized C++ | PASS |
| ASan/UBSan foundations (leak detection off) | local | PASS |
| LeakSanitizer | host tracing restriction | BLOCKED |
| Prisma 161 and 531-frame sample curve evaluation | local, 322,782 finite scalar samples combined | PASS |
| Qt loopback HTTP, SSE, catalog and contextual review | isolated workflow | second run PASS on 7ab0973; first run retained as FAIL |
| Physics kernel and Qt JSON bridge | component run 50238264604 | PASS |
| Prisma animation, native scene and archive fixtures | component run 50238264604 | PASS |
| 5000 bones | native foundation hard limit 4096 | BLOCKED |
| 10000 editor mutations and renders, many projects | full GPU editor unavailable | NOT RUN |
| 1,000 rig creations, 10,000 FK transforms and 1,000 FK→IK switch pairs | local renderer-independent workload (not editor operations) | PASS |
| 100/1,000/4,096 bone FK chains | local, finite positions and expected end positions | PASS |
| Interactive weight strokes and 1,000 editor undo/redo cycles | editor rigging unavailable | NOT RUN |
| 1000 modal cycles, DPI changes, real AI calls, GPU/hardware stress | Windows runtime unavailable | NOT RUN |
| 72-hour continuous soak | not elapsed; no suitable Windows runner | NOT RUN |

Commands: `g++ -std=c++17 -Wall -Wextra -Werror -O2 tools/rig/test_foundations.cpp -o /tmp/mf-audit-foundations && /tmp/mf-audit-foundations`; `g++ -std=c++17 -O1 -g -fsanitize=undefined,address -fno-omit-frame-pointer tools/rig/test_foundations.cpp -o /tmp/mf-audit-rig-san && ASAN_OPTIONS=detect_leaks=0 /tmp/mf-audit-rig-san`. Parser command: `g++ -std=c++17 -O2 -Wall -Wextra -Werror tools/prisma/test_animation.cpp -o /tmp/prisma-animation && /tmp/prisma-animation`. Local sample curve audit used the existing parser and per-frame finite scalar evaluation on the two supplied project streams; sample files are external.

Reproducible additional kernel workload: `g++ -std=c++17 -Wall -Wextra -Werror -O2 tools/rig/test_audit_workload.cpp -o /tmp/rig-workload && /tmp/rig-workload`. Actual local measurement 18,704 microseconds in the in-repository source run; 5,000-bone input was explicitly rejected by the capacity check. This is not a 5,000-bone successful calculation.

Third component run [50238673851](https://github.com/KBRDevUz/MotionForge/actions/runs/50238673851) passed all suites on c61d904. New narrow viewport and Apply bounds assertions passed. Windows build-only run [50238673938](https://github.com/KBRDevUz/MotionForge/actions/runs/50238673938) passed the isolated installer fixture stage; full compile/package remains pending.

Final run [50239012915](https://github.com/KBRDevUz/MotionForge/actions/runs/50239012915) PASS: Qt and geometry assertions, rig foundations and additional workload, rig JSON bridge, physics kernel and JSON bridge, Prisma animation, scene converter and archive fixtures. Actual user samples were tested only locally; the CI compiles, but cannot execute, the optional owner-supplied sample audit tool without those assets.
