# Known issues and scope limits
Source-confirmed addressed in this patch (full runtime validation remains open):
1. No searchable model list in chat composer.
2. Favorites were not directly actionable in chat chooser.
3. No manual catalog refresh beside composer.
4. Global Apply/Reject footer rather than contextual proposal.
5. Global retry rather than response-specific prompt.
6. SSE data parsed one line at a time without event boundary.
7. Malformed known structured block fields not fully checked.
8. Public prompt-only answers could remain in scene-sharing history.
9. Two-link IK collinear stall and inner reach calculation; large quaternion overflow.
10. Request preferences lacked a scoped reset.

Open blocking groups:
- Generic bone authoring/rigging and weight painter not wired to supported editor data/history/render.
- Cloth/hair/secondary motion integration and full angular/shape physics.
- Comprehensive markdown, attachment, interaction and typed native protocol coverage.
- Original approved Lumi avatar and app-wide cohesive icon/UI reconstruction.
- Unified exhaustive persistent settings with restart and runtime validation.
- Real provider authentication/streaming, quotas, free catalog and approved mutation/undo verification.
- Actual Prisma/Mine-imator/Blockbench render/import including missing external assets.
- Windows GPU black screen, native dialogs, full render/export and save/recovery testing.
- Setup, repair, uninstall, update and website/server end-to-end.
- Performance and 72-hour soak gates, LeakSanitizer environment restriction.

This enumerates ten addressed issue groups and ten outstanding groups from the targeted audit, not a count of all defects in the repo. Component PASS does not close full integration blockers. Do not publish stable while any group has unexecuted mandatory checks.

First isolated run 50237945663 compiled the Qt test, then failed the new contextual-card visibility assertion. The follow-up uses explicit review-object lifetime instead of QWidget paint/visibility as the active state and shows the review card; this correction requires another successful run. Other suites were skipped on the first run. Second run 50238264604 passed all component suites, but manual visual review found a narrow clipping fault (right edge of review), an invisible dark refresh glyph and duplicate footer text. The layout follow-up addresses these, with geometry assertions. Global Home settings navigation now uses two rows below 540px and guards overlay input; GML translation still requires the Windows audit build.

Final component regression 50239012915 PASS; all three images inspected, the 280px card no longer has the earlier horizontal clipping or clipped pending-state text. Full-product gates remain open. Windows build 50238673938 is a build-only workflow on c61d904, before the final copy-only change and additional test tooling.
