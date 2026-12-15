# Attribution and provenance

This document separates MotionForge's project identity and stewardship from the authorship and licensing of its inherited code, imported-format adapters, assets and dependencies. It describes evidence; it does not assign copyright, grant a license or establish exclusive ownership.

**Audit baseline:** default-branch commit [`a7a51232`](https://github.com/KBRDevUz/MotionForge/commit/a7a51232f4ccf96685bc4919ec0d2d3f5c622585), inspected on 15 December 2026. It includes the updater merged through [PR #5](https://github.com/KBRDevUz/MotionForge/pull/5). Subsequent compilation repairs are tracked separately in [ARCHITECTURE.md](ARCHITECTURE.md).

## Attribution structure

| Layer | Appropriate attribution | What that attribution means |
| --- | --- | --- |
| MotionForge identity and project direction | **Khamroqulov Doniyor (kbrdev)**, project-declared creator and integration lead | Establishes the MotionForge initiative, feature direction and coordination role; not a claim to all inherited code |
| Repository stewardship | **KBRDevUz**, owner and observed current maintainer account | Repository metadata and recent development activity establish account stewardship; commit identity alone does not establish personal authorship of every line |
| Original Mine-imator application | **David Andrei and contributors**, as credited in the inherited application | Original application/editor/engine work remains separately attributed |
| Simply Upscaled / MI SU baseline | **YogaindoCR and contributors**, with the imported history retained | The imported fork's changes and contributions are part of the inherited baseline |
| Blockbench | **JannisX11 / Blockbench contributors**, for the separately maintained application and referenced format behavior/documentation | Compatibility target and reference source; not presented as a MotionForge-created or embedded application |
| Prisma3D | **Prisma3D's respective authors/rightsholders** | Compatibility/workflow target. Their application and assets are not attributed to MotionForge's creator |
| Native dependencies, shader code, fonts and tools | Their respective authors and license notices | Terms vary by component and must be retained and satisfied separately |
| AI-assisted development | ChatGPT/Codex assistance in the development/documentation workflow covered by this audit | Assistance does not establish clean-room provenance, erase third-party obligations or determine copyright ownership |
| Automation | GitHub Actions and GitHub merge/commit tooling where shown in history | Records execution of a workflow or merge; a bot account is not a substitute for identifying the original human/software source |

The creator's name and alias are project-owner declarations, reflected in [the audited README](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/README.md) and [About implementation](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/popup_about_draw/popup_about_draw.gml). No independent biographical or legal-identity verification is implied.

## Verified source lineage

The initial application import is unusually clear in the Git object history:

| Object | Exact revision |
| --- | --- |
| MI SU revision selected for import | `0cec786f56bc880461a6dca681d5da601c83bbb0` |
| MotionForge import commit | `b6469d759af248f35932bc05ea14ce417d4d16a6` |
| Shared source tree | `7023a692c39c27aa293c66871ff75b1eeee26eef` |
| Local parent before import | `f7d9c842e14e41cadd4ba0c9000ec4e00f446cbe` |

Both the [upstream MI SU commit](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build/commit/0cec786f56bc880461a6dca681d5da601c83bbb0) and the [MotionForge import commit](https://github.com/KBRDevUz/MotionForge/commit/b6469d759af248f35932bc05ea14ce417d4d16a6) reference the same tree. The import has both the local parent and the upstream revision as parents. The [import workflow](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/.github/workflows/import-misu.yml) records and checks those exact revisions.

Accordingly, the baseline code and assets were **copied as an exact inherited tree with history preserved**. They were not independently recreated by MotionForge merely because the repository has a new name or GitHub metadata does not mark it as a fork. GitHub's fork-network classification is not an authorship or licensing conclusion.

Subsequent MotionForge commits modify that baseline and add integration modules, UI controls, native bridges, tests, documentation, product metadata and packaging. The [baseline-to-main comparison](https://github.com/KBRDevUz/MotionForge/compare/0cec786f56bc880461a6dca681d5da601c83bbb0...a7a51232f4ccf96685bc4919ec0d2d3f5c622585) identifies changed files. A file being newly added in that comparison proves when it entered this repository; it does not prove that every expression in it is independently authored or free of external obligations.

## Preserved upstream credits

The inherited About window names **David Andrei** as Mine-imator's creator and lists development credits for **David**, **Nimi** ([NimiSqrd](https://github.com/NimiSqrd)), **mbanders** ([mbandersmc](https://github.com/mbandersmc)) and **Marvin** ([minetoblend](https://github.com/minetoblend)). It credits **Voxy** for UI/branding and retains a beta-testing list. These are preserved application credits, not a complete forensic map of contributions or a new claim that these people worked on MotionForge's additions.

The imported MI SU history also records contributions under public handles including **YogaindoCR**, **ForestWolf99** and **CreeZZio**. Examples include [constraints fixes](https://github.com/KBRDevUz/MotionForge/commit/64e85f90254ad0230a89d0fa5ca76f5578ad1b6c), [god-rays work](https://github.com/KBRDevUz/MotionForge/commit/e8946d119e670846fc0013bc1edc5b907770e748) and [keyframe recording integration](https://github.com/KBRDevUz/MotionForge/commit/0cec786f56bc880461a6dca681d5da601c83bbb0). These examples are non-exhaustive; original notices and history remain the primary attribution record.

The historical Mine-imator MIT license has its own exact copyright wording, discussed in [LICENSE_AUDIT.md](LICENSE_AUDIT.md). Current display credits and historical legal notices should be preserved in their respective forms rather than rewritten to make them appear uniform.

## MotionForge-specific integration work

| Area | Repository evidence | Attribution/provenance conclusion |
| --- | --- | --- |
| Prisma3D adapter and mesh/skin integration | New `CppProject/Prisma/` modules, `Render/MeshSkin.hpp`, importer bridges and native/GML changes | Added during MotionForge's integration work; observed format conversion is distinct from the original Prisma3D application |
| Blockbench adapter | New `CppProject/Blockbench/` modules and `.bbmodel` import bridge | MotionForge-specific native converter using referenced format behavior; independent legal provenance is not established merely by being C++ rather than Blockbench's implementation language |
| Weather extension | New weather state/render helpers and modifications to scene/render/save/load controls | An extension of inherited editor/render systems, not a wholly new renderer |
| Physics baking | New primitive solver/JSON bridge plus GML timeline/history integration | New solver/integration files relative to the baseline; existing timeline and undo infrastructure remain inherited |
| Cinematic controls | New helper/preset scripts plus modifications to camera, target, projection and effect paths | Combines new controls/fixes with inherited camera/path/constraint/effect infrastructure |
| Branding and metadata | MotionForge product names, new app-icon resources, version metadata and founder credit | Identifies the new project; does not relicense the underlying application or establish rights in every visual element |
| GitHub updater | Source, tests and documentation integrated through PR #5 | Included in the audited main snapshot; source integration does not establish a published release or completed live Windows update |

For exact behavior and implementation limits, consult [FEATURES.md](FEATURES.md). The legal/provenance status of additions, dependencies and reference-derived material is assessed in [LICENSE_AUDIT.md](LICENSE_AUDIT.md), using **UNVERIFIED** where the available evidence does not establish a permission or origin.

## Contributors and AI assistance

The present development workflow includes AI assistance for implementation, analysis, testing/review and documentation. This audit itself was prepared with AI assistance under the project owner's instructions. Repository authors/committers identify accounts involved in recording changes; they should not be used to calculate an unsupported percentage of personal or AI authorship.

Human maintainers remain responsible for accepting changes, checking behavior, retaining notices, reviewing provenance and deciding what can be distributed. AI output may resemble or derive from third-party material and must be reviewed under the same provenance and license standards as other contributions. This document does not treat an AI tool as an original author of Mine-imator, Blockbench, Prisma3D or their underlying technologies.

A complete contributor roster, contributor license agreements, copyright assignments, employment-derived rights and a per-file AI-use ledger are **UNVERIFIED**. No such arrangements are invented by this attribution document.

## Ownership and distribution boundaries

MotionForge's project identity, direction, documentation, assets and newly written integration portions may have separately attributable contributions. Establishing who can license a particular portion requires its actual provenance, author/contributor arrangements, any tool/provider terms and applicable law. This audit does not assign those rights or declare exclusive ownership.

A project-specific license, if adopted later by an authorized rights holder, must accurately state what it covers. It cannot silently replace an upstream license, cover material the licensor does not control, or eliminate obligations associated with linked libraries, copied shader code, fonts, Minecraft assets or bundled tools. A newly written notice and a compiled executable are not substitutes for permission evidence.

Use [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for retained notices and component attribution. Use [LICENSE_AUDIT.md](LICENSE_AUDIT.md) for the actual permission gaps and public-distribution readiness assessment. No ownership transfer, new license, endorsement or commercial-distribution authorization is created here.
