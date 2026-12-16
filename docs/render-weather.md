# Rendering and retired weather

MotionForge no longer executes the custom precipitation or particle-geometry pass. Legacy project weather fields are preserved for compatibility but do not generate new particles, surface effects or lighting. The original timeline particle editor, native sprites and .miparticles remain supported.

## Render preview

Hidden Realistic movie preview skips intermediate sample-buffer unpack operations; final samples are still unpacked for encoding. Verify parity on Windows DX11 and OpenGL.

## Plugin providers

A project-enabled SDK 6 particle.emitter provider can return a validated editable native emitter, not its own GPU renderer. See [editor integration map](editor-integration-map.md).
