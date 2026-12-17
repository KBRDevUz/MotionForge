# Lumi Agentic and PHP portal integration

The Home marketplace and installed Extensions are in-window pages. They retrieve the bounded SDK registry at `https://s270.surkhandc2.uz/api/plugin.json`. Local installation continues to work offline; package checksums, native fingerprints and worker isolation are unchanged. The signed updater uses the portal's cached release list for anonymous metadata first, then GitHub on failure or when no candidate exists. Private/token-based release requests stay with GitHub. Asset checks and manifest verification remain native.

AI provider settings are found on Home > Settings. Windows secrets are stored in Credential Manager; other platforms retain keys only in the running process. Provider/model preferences are saved separately. Lumi Agentic in the editor has editable provider-model, selected model/track and effect-subtype controls. It sends the conversation, filtered numeric scene data, active workspace/project/playhead/tempo/renderer context and BYOK key to the temporary HTTPS host, not to an arbitrary user-chosen URL. Do not enable production traffic until the hosting privacy/logging policy and PHP gateway are configured.

Seven category-aware tools (edit_scene, animate_tracks, adjust_camera, adjust_materials, adjust_lighting, adjust_effects, adjust_environment) share a bounded native keyframe proposal protocol. The gateway and editor check track and property authority. The AI bridge supports up to 64 editable selected tracks and 64 proposed keyframe-property edits per completed response. It uses a bounded allowlist of native timeline, camera/tracking, material, lighting, environment and camera-effect channels. It cannot run commands, load arbitrary files, create procedural geometry, destructively edit old keys, or access plugins. Review the complete proposed batch before applying. The current project epoch, playhead, selected unlocked tracks, channel compatibility, duplicate edits and existing keyframe conflicts are validated before inserting any frames. Each affected track owns an undo history entry. Model/provider support for tool calls varies.

## Windows acceptance checklist

- Open/close Curve editor, confirmation, Lumi Agentic and settings under DX11 and OpenGL; no white backing store, stuck focus, blank frame, oversized confirm or lost project.
- Home settings: wide and narrow windows, category navigation, scrolling, keyboard controls, save/reopen.
- Set render preview on/off in settings and reopen the app. Export image/video with different preview defaults; P only changes the current preview UI.
- Home marketplace: offline installed list, hosted catalog, local install, declared version update, enable/disable, uninstall, signature rejection and safe mode.
- Use real configured provider keys on staging for OpenAI, Gemini, Groq, Grok, DeepSeek, Mistral and OpenRouter. Exercise cancelled, timed out, bad API key, invalid model, provider rate limit, partial stream, text-only and multi-track edit responses.
- Reject an unselected or locked track, duplicate property edit, unsupported channel, existing keyframe collision and any stale project. Undo/redo and save/reopen each accepted multi-track batch.
- Confirm camera presets render, replay and persist.
- Validate installer/uninstaller on Windows (Inno 6.6+ dark wizard; older versions fall back to modern wizard).

The desktop is a plugin consumer: local package installation and project-scoped use/settings remain, but developer preview is removed. Use the separately distributed SDK CLI or the website settings builder to author extensions.

No interactive Windows runtime or hosting deployment is claimed by source translation alone.
