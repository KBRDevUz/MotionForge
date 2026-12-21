# Original Prisma3D native format — observed, not a complete specification

Official application: [Prisma3D](https://prisma3d.net/). Original serializer is not fully available here; use supported app Save/Export and validated version-specific specimen. MotionForge source CppProject/Prisma/PrismaDocument.hpp provides **observations** of input only. These observations are not a general Prisma3D native writer.

| Native file | Observed role |
| --- | --- |
| .prisma | Observed ZIP container with .proj and optional .pobject, .pclip, texture/media assets; preserve member paths |
| .proj | Binary project document (observed MessagePack payload after 4-byte header) |
| .pobject | Native scene/model object, geometry and component data |
| .pclip | Animation document; matching object/rig required |

Observed headers (four bytes): legacy 25 20 00 00 / 26 20 00 00; modern project 14 D3 82 18 and observed 14 D3 81 B5/B6 variants. Do not assume all versions use the same header or root. Legacy project root has four fields, observed object/material/mesh tables at indices 1/2/3. Modern project root has five fields, observed objects/materials/clip groups at 1/2/3. Modern object roots may have three/four fields, object/mesh tables at 1/2 and optional reference table at 3. A recognized clip root has nine fields with map at index 2. Unknown data may be mandatory; preserve bytes, do not synthesize guessed tags.

Observed object records [id, name, components, parent, …]; component types include PTransform with localPosition/localEulerAnglesHint/localScale, PCamera, PLight, PMeshRenderer, PBone, PText3D, PSky. Preserve actual IDs and typed values. Quaternion order, matrix handedness, model orientation, camera FOV, keys/tangents/timebase are version-specific. Validate by a known asymmetric axis prop and one quaternion turn, imported parent-child pose, one-second native clip. Inspect duration rather than assuming array length or preview frame rate. Use genuine app export, reopen and scrub. Embedded/external textures, material slot mapping, atlas, alpha and media must resolve exactly. Original app UI availability varies by version/device; no guarantee of universal camera path, weather or particle component.

Never make a JSON or fabricated MessagePack file and label it Prisma3D. If unable to run original app and no verified writer, provide genuine exchange asset and handoff with native file generation marked NOT RUN.
