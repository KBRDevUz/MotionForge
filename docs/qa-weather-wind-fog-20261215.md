# MotionForge dynamic weather QA build — 15 December 2026

The source of this QA build is `3b5029d4fe6a3a8c7efae7c0b189de474331c4ec` from PR #19. This branch triggers the Windows x64 build and verified Setup/ZIP packaging. It does not publish a tag or release.

Acceptance: quick/standard/realistic weather shader and fog parity, on/off wind, dry-clear behavior, cloud direction, gust variation, reverse timeline scrubbing, fog color override and no regression in old project files. Windows build and package smoke tests are automated; desktop visual QA remains separate.
