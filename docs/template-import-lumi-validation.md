# Template compatibility and Lumi Agentic preview

This change targets two independent import format errors and the native Lumi chat layout. It does not claim byte-for-byte Vexel rendering equivalence or certified Windows GPU stability.

## Imported formats

- Prisma3D legacy header `26 20 00 00`: support the actual four-table document and geometry representation; recognize the integer unset-playback sentinel only in this revision.
- Mine-imator Vexel Build v1.3.2, project format 46: validate structure, object IDs, supported types, template references, hierarchy and bounded keyframe memory. Load through the existing Continuation format 35 conversion path so old camera, background, flat render and texture animation speed settings receive the established compatibility translations. Other format-46 forks remain unsupported. Vexel-specific smoke/render features are not reproduced.
- Project ZIP: preserve nested asset paths in a new managed Projects/prism session, reject unsafe or ambiguous archives, never overwrite the original source.

User-supplied template assets are not included in the repository or in CI artifacts. The synthetic regression fixtures exercise only the supported formats.

## Lumi

- Native per-message Qt widgets with Markdown rendering, bounded history, copy, selectable text, safe external HTTPS link confirmation, and streamed updates throttled to 70 ms.
- Compact model selector, collapsible scene scope, expanding composer with mutually exclusive Send/Stop, and accessible native controls. Movable left/right/floating dock; theme follows the editor. Custom palette-aware toolbar glyphs and a bottom-following conversation keep review content accessible while respecting manual scrolling.
- LUP 1.0 final `lumi-ui` JSON envelope; legacy `mf-ui` supported. Strict version, payload, nesting and record limits. Native text, Markdown, summary, checklist, table, comparison and code display; unimplemented components fall back safely. Provider-provided HTML, scripts, arbitrary actions, or fake progress are not executed.
- Actual proposed keyframes are reviewed in an editable-scene-validated native table with Apply/Reject. Narrow docks display a compact, scrollable two-line keyframe review instead of forcing the user to scroll through table columns. Scoped target/property checks, duplicate prevention, explicit permissions and snapshot invalidation remain mandatory.
- Provider settings include tested discovery, credentials, favorites, request timeout, history and track limits, scene sharing and proposal permissions. Disabling sharing sends no scene context or previous conversation.

## Verification

Locally passed: C++ document, geometry and animation regression suites, real revision-26 template through all three readers (1,244 objects, 386 meshes, 191 materials, 174 animation channels, 7,049 scalar keys), and the Lumi/viewport source-contract suite. Structural inspection of the supplied Vexel project found 327 tracks, 628 keyframes, 20 templates and 21 resources. These counts do not establish final image fidelity; missing source dependencies and unsupported geometry/effects can affect it.

CI runs the native Qt full scene and ZIP conversion fixtures, loopback SSE chat, privacy and proposal handling, malformed LUP fixtures, bounded message widget stress and docking checks, and emits an offscreen Lumi screenshot. Windows packaging only runs if the preflight succeeds. The complete Windows graphical runtime, real external AI services, long-duration soak tests and full visual acceptance audit are still required before a production release.
