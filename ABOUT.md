# About MotionForge

## Identity at the audited snapshot

| Field | Finding and evidence |
| --- | --- |
| Project name | **MotionForge**; native target and product metadata use this name |
| Official project repository | [KBRDevUz/MotionForge](https://github.com/KBRDevUz/MotionForge) |
| Repository owner | GitHub account **KBRDevUz**, verified from repository metadata |
| Project creator / integration lead | **Khamroqulov Doniyor (kbrdev)**, declared by the project owner and recorded in the repository README, About window and native metadata |
| Current maintainer | **KBRDevUz** is the observed repository stewardship/commit account; the project identifies it with its creator. This is not evidence of sole line-by-line authorship |
| Category | Minecraft-focused desktop 3D scene creation, animation and rendering software; native editor integration and file-format interoperability |
| Main current target | **Windows x64** packaging; other native build paths exist with separate validation requirements |
| Development status | Early integration / prerelease development; see [`VERSION`](VERSION) for the current source version |
| Audited main revision | [`a7a51232f4ccf96685bc4919ec0d2d3f5c622585`](https://github.com/KBRDevUz/MotionForge/commit/a7a51232f4ccf96685bc4919ec0d2d3f5c622585), 15 December 2026 |
| Updater integration | GitHub updater merged through [PR #5](https://github.com/KBRDevUz/MotionForge/pull/5); complete Windows update validation remains separate |
| Distribution status | Repository private and no MotionForge tags/releases published at audit start; public-distribution permissions remain unresolved |

The creator's name is a project attribution supplied by the owner, not an independent biographical identity check. No employment history, education, awards, professional qualifications, personal contact details or private identity records are asserted here.

## Purpose and audience

MotionForge aims to provide a coherent Minecraft-oriented scene and animation workflow while retaining the existing Mine-imator/MI SU editor architecture. Its current work focuses on bringing selected model and animation data into that editor, adding reproducible environmental and camera controls, and producing editable animation from a bounded physics simulation.

Its intended audience includes Minecraft animators, scene creators, model/asset authors who use supported import formats, and developers evaluating or extending this native editor. The audience description is a project direction; it does not imply a measured user base, adoption statistics, a commercial customer list or accessibility certification.

The project's distinguishing aim is integration inside the inherited native timeline and resource system. Imported objects, generated camera moves and physics results are prepared for that system rather than maintained as separate external editing applications. The scope and limitations of those integrations are listed in [FEATURES.md](FEATURES.md).

## Creator profile

**Khamroqulov Doniyor, known as kbrdev, is identified by the project as MotionForge's creator and integration lead.** His role is to establish the project's direction, define the desired combination of Minecraft scene creation and compatible model/animation workflows, and coordinate the development and review process under the KBRDevUz repository.

This is a stewardship and product-direction description. It does not describe him as the original author of Mine-imator, Simply Upscaled, Blockbench, Prisma3D, Qt or any other inherited technology. It also does not claim that he personally wrote every implementation, test, document, asset or build script committed under the maintainer's account.

### Role and evidence boundaries

| Responsibility | Accurate description | Evidence boundary |
| --- | --- | --- |
| Establishing project direction | Defines MotionForge's name, integration goal and requested feature priorities | Project-owner declarations and the recorded project/architecture decisions support this role |
| Combining workflows | Requests selected Minecraft scene, model-import and animation workflows in one native editor | The implementation consists of an inherited editor plus specific adapters/extensions; it is not a merger of all three applications |
| Defining technical requirements | Specifies features such as weather, physics baking, cinematic tools, import compatibility, safer updates and Windows packaging | The repository contains corresponding code, tests and documentation; completeness is assessed feature by feature |
| Managing architecture and development | Directs work within the existing GML/CppGen/C++/Qt architecture and its repository workflow | The earlier decision to retain MI SU's native stack is recorded in commit history; it is not evidence of having authored the inherited engine |
| Using AI-assisted tools | Uses an AI-assisted development/documentation workflow, including ChatGPT/Codex assistance in the work documented by this audit | Assistance can include implementation, investigation, review and documentation. No percentage of AI-written or personally written code is established |
| Testing and review | Has the maintainer's responsibility to define acceptance criteria, review changes and decide whether a build is suitable for use or distribution | Automated test/build evidence is documented separately. A personal, comprehensive manual test campaign by the creator is **UNVERIFIED** |
| Ongoing maintenance | Maintains the project identity/repository direction through the KBRDevUz account | A complete maintainer roster, legal entity, contributor agreement system and maintenance-service commitment are **UNVERIFIED** |

The profile intentionally distinguishes responsibility from a claim that every duty has already been completed. For example, making a feature request or accepting a commit does not establish exhaustive runtime testing, clean-room implementation or clearance to distribute third-party material.

## Origins and technical continuity

The project imported MI SU revision [`0cec786f`](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build/commit/0cec786f56bc880461a6dca681d5da601c83bbb0). MotionForge import commit [`b6469d75`](https://github.com/KBRDevUz/MotionForge/commit/b6469d759af248f35932bc05ea14ce417d4d16a6) points to exactly the same Git tree, `7023a692c39c27aa293c66871ff75b1eeee26eef`, and preserves the upstream revision as a parent. That is direct evidence of inherited source, not merely inspiration.

The inherited application includes GameMaker/GML editor logic, the CppGen translator, native C++ execution, Qt integration and graphics/media systems. MotionForge later adds or modifies adapters, scene controls, rendering behavior, tests, branding and packaging. [ATTRIBUTION.md](ATTRIBUTION.md) explains the authorship distinction, and [ARCHITECTURE.md](ARCHITECTURE.md) describes the actual execution model.

Early repository history contains a Rust foundation experiment and a decision to defer a rewrite. The audited current tree contains neither Cargo manifests nor Rust source files. Historical experiments must not be presented as the current application runtime.

## Relationship to the source tools

| Tool or project | MotionForge's actual relationship | Claim this does not establish |
| --- | --- | --- |
| Mine-imator | Inherited scene editor, animation and native-engine foundation through MI SU | A newly written engine or ownership of upstream code |
| Simply Upscaled / MI SU | Exact imported baseline followed by MotionForge modifications | That all MI SU contributions have one author or one established blanket license |
| Blockbench | Import compatibility with a documented subset of `.bbmodel` data | Embedded Blockbench UI, its plugin system, all its codecs or complete feature parity |
| Prisma3D | Import/inspection/conversion of supported native project and asset data | Embedded Prisma3D code/application, full scene parity or a native round-trip exporter |
| Minecraft | Subject matter, scene assets and ecosystem compatibility | Mojang/Microsoft endorsement or rights to redistribute every Minecraft-related asset |

## Vision and future direction

The proposed long-term direction is a reliable Minecraft scene environment with consistent import behavior, editable animation, clearer asset management and more capable creation tools. Expansion should preserve project compatibility, make unsupported data visible, and use measured rendering/interaction tests.

Advanced model editing, broader rigging tools, a plugin architecture, more export routes and AI-assisted creation are **future proposals**, not existing product capabilities or funded delivery commitments. The phased [ROADMAP.md](ROADMAP.md) identifies prerequisites and evidence needed before those capabilities can be promoted as implemented.

## What the project does not claim

MotionForge does not claim exclusive authorship of its inherited code, complete equivalence to Blockbench or Prisma3D, verified support on every platform named in inherited scripts, numerical speed gains without benchmarks, or general commercial/redistribution rights based on repository visibility. The founder credit identifies the MotionForge project lead; it does not replace existing copyright notices.

The licensing audit identifies evidence and unresolved questions. It is not a new license, a copyright assignment or a legal opinion. Public distribution should follow documented permissions and component compliance review, as detailed in [LICENSE_AUDIT.md](LICENSE_AUDIT.md).

## Evidence pointers

- [Audited README and creator declaration](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/README.md)
- [About window and preserved upstream credits](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/GmProject/scripts/popup_about_draw/popup_about_draw.gml)
- [Native product metadata](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/CppProject/Asset/Icons/appicon.rc)
- [Native-stack architecture decision](https://github.com/KBRDevUz/MotionForge/commit/f7d9c842e14e41cadd4ba0c9000ec4e00f446cbe)
- [Pinned MI SU import workflow](https://github.com/KBRDevUz/MotionForge/blob/a7a51232f4ccf96685bc4919ec0d2d3f5c622585/.github/workflows/import-misu.yml)
- [Repository metadata](https://api.github.com/repos/KBRDevUz/MotionForge), which may require access while the repository is private
