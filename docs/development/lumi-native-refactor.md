# Lumi Agentic native preview
This is a build-only change based on Alpha 12. Do not tag or publish from this branch.

## Behavior
- Ctrl+L toggles the dock inside the main editor. Closing the dock retains the session; New archives up to 12 in-memory conversations. A project epoch change resets model context and invalidates pending keyframe proposals.
- Direct local and compatible profiles discover models from their API and send chat straight to that endpoint. Local HTTP is restricted to loopback; HTTPS supports hosted endpoints. The seven previous cloud profiles retain the existing MotionForge chat gateway, with direct provider model discovery. Credentials remain in Windows Credential Manager. Anonymous access depends on the particular provider and model, and is not guaranteed.
- Native QTextDocument Markdown, no HTML or remote resources; optional mf-ui v1 typed notices, summaries and lists. Direct providers may include edits in the protocol, but these are previewed and must pass the existing editor's native validation and undo path. Legacy gateways must still send the validated edits SSE event; text cannot bypass it.
- Settings use actual model discovery and no fabricated default IDs. The general Home preferences retain their three native categories, now accessible on narrow windows.
- Project reset clears final viewport surfaces and render-pass state; scene import invalidates the render lists. Invalid zero legacy output dimensions and tempo fall back to defaults.

## Manual Windows acceptance checklist (not yet executed)
- Open your real Mine-imator template from Home, File Open and Import Asset, including Quick, Standard and Realistic view rendering. Check scene and work/active cameras, imported resources, save/reopen, and export.
- Open/close Ctrl+L in DX11 and OpenGL; drag and resize the editor; check viewport/timeline coordinates, fullscreen, 75/100/150% UI scale, light/dark themes, and mouse/key focus in prompt and editor.
- On a machine running Ollama, LM Studio or llama.cpp, discover installed models and stream a response with no API key if allowed.
- With authorized user credentials or anonymous supported models, repeat model discovery/chat on the cloud profiles; check timeout, errors, and stop.
- Select two editable tracks. Request a proposal; change project, selection, playhead, or values before Apply and verify the old batch cannot apply. Confirm a valid proposal, then verify undo.
- Test history, new chat, response copying, malformed protocol, invalid numeric edits, and no external images or HTML loading.
- Provider artwork and comprehensive editor-wide settings redesign remain follow-up work. Credential-backed provider and runtime Windows checks must pass before release.
