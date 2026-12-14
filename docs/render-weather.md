# Weather and export performance

Weather uses a deterministic, camera-neighborhood world-space vertex buffer rather than a 2D overlay. The same buffer is reused across color, depth, lighting and progressive sample passes. Density is bounded to 300/600/900 particles; each is two crossed quads. Positions are animated by timeline time, with the existing environment wind direction and strength. Weather is saved in project environment fields and participates in undo/redo. It is excluded from picking, shadow-map depth and transparent-background exports. Ground clipping only uses the built-in ground plane; no scene collision, accumulation, thunder, keyframes or volumetric simulation yet.

Hidden Realistic movie preview skips intermediate sample-buffer unpack operations, but the final sample is always unpacked for encoding. Image exports retain intermediate unpacking because the existing cancellation behavior saves the partially rendered image. No quality settings are lowered. This optimization requires GPU output parity tests with preview on/off.

Native full build and visual tests remain required; no performance percentage is claimed.
