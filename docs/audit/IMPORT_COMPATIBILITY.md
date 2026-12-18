# Import compatibility
Baseline PR #41 preserved source FPS/end-frame, normalized UVs, supported an external texture folder and restored native QFileDialog behavior. Two user-provided Prisma scenes were examined locally without publishing their assets.

| Sample | Frames (inclusive) | Scalar curves | Finite samples | Curves changing in second half | Missing unique external image references |
|---|---:|---:|---:|---:|---:|
| Proyek baru 57 | 0–160 | 336 | 54,096 | 90 | 2 |
| Sad Cat Dance | 0–530 | 506 | 268,686 | 154 | 6 |

Both source documents use 30 fps. The parser and numeric curve sampler reached every frame, but this does not prove scene conversion, rendered texture parity, camera transformations, audio, skeletons, or project save/reopen. Missing image references require the author-supplied texture files; do not manufacture replacements or silently report all textures restored. Synthetic scene/archive conversion fixtures are in the new CI. Mine-imator three entry points, model modal/black-screen behavior across DX/OpenGL and Blockbench/mesh actual project compatibility still require full runtime testing. The supplied projects and screenshots are not included in the public repository.

Reproduce the numeric audit with the new in-repository utility: `g++ -std=c++17 -O2 -Wall -Wextra -Werror tools/prisma/sample_curve_audit.cpp -o /tmp/sample-curve-audit`, then `/tmp/sample-curve-audit /local/extracted-one.proj /local/extracted-two.proj`. The tool is bounded to 256 MiB per stream, 1,000,000 end frames and 10,000,000 evaluated scalar samples per input. It never attempts remote resource reads. The owner-supplied originals remain local. Third CI run passed synthetic parser, scene and archive tests.
