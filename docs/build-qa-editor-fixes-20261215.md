# MotionForge Windows x64 QA build

This branch copies `fix/updater-public-prerelease-20261215` at commit `5c5debea203b7ac1da6f68910014eeb06cc155c7` to exercise the existing Windows release build workflow **without publishing a release**.

QA targets: public updater fallback, automatic Prisma3D conversion, camera idle filtering, combined precipitation, Settings / render preview, and File > Shader import.

Merge and release require a successful full Windows compilation and manual DX11 / OpenGL scene tests.
