# MotionForge branding migration

The executable/target, installation directory, main window captions, welcome screen, About title and English interface strings use MotionForge. The About window and Windows executable metadata identify **Khamroqulov Doniyor (kbrdev)** as MotionForge's founder. The original Mine-imator and Simply Upscaled authors retain their separate upstream credits.

The approved purple MotionForge artwork is embedded in the Windows executable as a 32-bit icon at 16, 20, 24, 32, 40, 48, 64, 128 and 256 pixels. A 512-pixel PNG is embedded for the Qt application icon. The GameMaker Windows icon resources use the same artwork. The native About wordmark still uses the editor's typography; the separate legacy splash artwork and upstream services are unchanged.

`VERSION` defines MotionForge's application release version, starting at `0.1.0-alpha.1`. Windows product metadata and package/update manifests use this version. Existing project-format identifiers, the key system, the internal `.yyp` filename and user-data paths retain upstream compatibility.

The Windows release workflow verifies a complete native build, executable icon/version resources and the portable package. Windows desktop rendering and interaction require separate validation. macOS and Linux packages require their own native build and runtime validation before publication. Branding changes do not alter the upstream or third-party licenses.
