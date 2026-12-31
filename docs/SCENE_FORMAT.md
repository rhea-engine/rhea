# Rhea Scene Format and Compatibility

The Rhea scene format is an INI-like text format used to describe scenes, worlds,
resource libraries, scene templates, GUI layouts, and other typed resources.
This document describes the format-version contract, not a complete reference
of every available Rhea type.

## Document structure

A scene file contains named sections and key/value pairs. Values can include
strings, numbers, booleans, and parenthesized arrays. Section names describe
elements; a slash in a section name describes a nested element.

```ini
[scene]
format_version=2
name="example"

[player]
type="//rhea/item"
position=(0.0, 1.0, 0.0)

["player/mesh"]
type="//rhea/mesh_component"
meshRef="/resources/player_mesh"
```

- `[scene]` describes the document root. If present, it must be the first
  section and must not be repeated. Comments may precede it.
- The root defaults to type `//rhea/scene` and to the name supplied by the
  loader if no explicit name is given.
- Each non-root section must declare its `type`. Types and their properties
  are defined by the engine, enabled Fabrics, or the application.
- `format_version` is reserved document metadata in the root section, not a
  configurable property of the root element.

### Resource references

Format compatibility includes the interpretation of resource references, not
only the syntax of the file. Registered and dynamic resource references use
the common resource context and resolution rules. For example:

| Reference | Meaning |
| --- | --- |
| `player_mesh` | Local unit reference in the current instance |
| `./models/player.glb` | Relative to the source document's directory |
| `../textures/player.png` | Relative to the source document's parent directory |
| `/resources/player_mesh` | Relative to the current project/context root |
| `//shared-assets/resources/player_mesh` | Absolute realm reference |
| `realm://shared-assets/resources/player_mesh` | Explicit realm URI |

A bare name in a resource-reference property is a local unit reference, not
implicitly a file name. Direct resource-loading requests can also accept bare
file names. Realm aliases and the active normal or staging unit tree are
resolved by the engine; their internal physical paths should not be written
into scene files.

## Scene format version

Every new or migrated scene document should declare a positive integer in
its root section:

```ini
[scene]
format_version=2
```

Use the current format version of the engine for which the content is authored.
Do not increase this number for ordinary edits to a scene or for a new release
of a world.

The declaration belongs in **each** scene document, including resource
libraries, nested or referenced scenes, and scene templates. A declaration in
`world.scene` does not apply to other files.

### Current compatibility policy

The implementation in
[`SceneFormat.h`](../Rhea/include/Rhea/Core/SceneFormat.h) defines the current
version and the minimum supported version. The initial explicit versioning
contract is:

| Format version | Status |
| --- | --- |
| 1 | Historical reference for the Rhea 0.4.0 scene conventions; not supported by the versioned loader |
| 2 | Current format, introduced in the Rhea 0.5.0 engine release |

Rhea 0.4.0 and earlier releases did not implement this format-version check.
The historical assignment of version 1 does **not** imply that every
unversioned file follows those conventions.

The current engine supports explicitly declared format 2 only. Future
releases may support multiple versions when compatibility or migration support
has actually been implemented and tested.

| Input | Current loader behavior |
| --- | --- |
| `format_version=2` | Accept the format and continue loading |
| `format_version=1` | Reject: unsupported older format |
| `format_version=3` or a higher valid integer | Reject: unsupported newer format |
| No declaration, including an omitted root section | Accept as unversioned legacy content and log a warning |
| Zero, negative values, strings, floats, booleans, arrays, empty or out-of-range values | Reject: invalid data |
| Repeated or misplaced root section | Reject: invalid data |

A positive version must fit in an unsigned 32-bit integer. Zero is reserved
internally for `UnspecifiedVersion` and must not be written in a file.

The legacy warning allows existing content to be tested and migrated
incrementally. It is not a compatibility guarantee, and unversioned files are
not automatically converted to format 2.

### What format compatibility guarantees

A supported version means that the loader accepts the declared format
contract. It does not prove that the entire scene is usable. In particular:

- Application-specific types must be registered by the client. A game scene
  using custom gameplay components may not load in Ceto.
- Referenced resources and enabled Fabrics must be available.
- Values, properties, and dependencies must also be valid for the relevant
  types. The format check is not a complete schema validator.
- Additional features added without a format change may still require a
  newer engine or particular client capabilities.

An unsupported format is detected before the scene is materialized.
`SceneLoader::parseIniFile()` returns `Error::Code::UNSUPPORTED_FORMAT` for
unsupported positive versions, with the declared version and supported
range in the error context. Invalid declarations return
`Error::Code::INVALID_DATA`.

The parsed version is retained in `SceneResource::SceneDefinition`, while
`format_version` is removed from the root property values. Programmatically
constructed definitions, including definitions generated from glTF, do not
have to declare a Rhea scene-file version.

## Shader definitions

Rhea `.shader` files use the same scene loader and format contract, even
though their root type is `//rhea/shader`.

```ini
[scene]
format_version=2
type="//rhea/shader"
name="lines"
code_hlsl="//rhea/shaders/shader_vp.hlsl"
code_glsl_vs="//rhea/shaders/shader_vp_vs.glsl"
code_glsl_fs="//rhea/shaders/shader_vp_fs.glsl"
input="color"
light_type="none"
topology="line_list"
```

The format version describes the Rhea shader **definition**, including how its
properties and input slots are interpreted. It does not version the GLSL or
HLSL source language. No separate shader-definition format version is
currently needed.

Built-in definitions and new project templates declare the current format.
External shader definitions without a version follow the same legacy warning
policy as scene files. GLSL, HLSL, glTF, GLB, OBJ, images, and other files that
do not use the scene loader do not receive this declaration.

## When to change the format version

A format version defines the serialized syntax and the compatible meaning of
built-in type IDs, properties, defaults, and references. It is independent of
the engine release number.

Increase the version when an incompatible change would make previously valid
content fail or silently acquire a different meaning. Examples include:

- Removing or incompatibly changing a serialized type or property.
- Changing the meaning of existing values or their defaults incompatibly.
- Changing resource-reference semantics or document syntax incompatibly.

Do not increase the version for ordinary fixes that preserve the contract,
performance improvements, C++ API changes with no serialized effect, or new
optional types and properties that leave existing documents valid.

Several breaking changes in one unreleased development cycle may be grouped
under a single new format version. Once a format has been released, its
contract must not be silently redefined. The minimum supported version should
only be changed to reflect the actual loader support policy.

When introducing a new format version:

1. Review breaking changes and document the required migrations.
2. Update the current version and, if appropriate, minimum supported version
   in `SceneFormat.h`.
3. Implement and test support for the declared supported versions.
4. Update the bundled scenes, shader definitions, and project templates.
5. Verify that compatible worlds load, and incompatible versions are rejected
   without replacing the active scene.

## Migrating older worlds

Do not migrate content merely by adding or changing `format_version`. Update
the actual declarations first, including all referenced scene files and
shader definitions. Keep the original content available until the migrated
world has been verified.

For format 2, review in particular:

- **Mesh materials:** `Mesh` no longer accepts its former `shader`, `texture`,
  `diffuse_tex`, or `normal_tex` shortcuts. Declare a material and assign it
  using `material`; define textures on that material using the input slots
  of its shader.
- **Material overrides:** use `materialRef` on a mesh component when an item
  needs its own material rather than the mesh's material.
- **OBJ geometry:** use a `//rhea/mesh` with a `geometry` reference to the OBJ
  file instead of the removed legacy Wavefront resource type. Keep material
  libraries referenced by the OBJ's `mtllib` directive and their dependent
  textures with the model.
- **Materials and shaders:** review shader inputs, slot types, default values,
  and texture names; verify rendering, especially where a mesh used to rely
  on implicit material defaults. Default mesh materials now use PBR.
- **Resource paths:** review relative, absolute, and project-relative
  references against the unified resource resolution rules.

For example, a textured mesh can be defined using separate resources:

```ini
[scene]
format_version=2
name="resources"

[crate_image]
type="//rhea/image"
path="./crate.png"

[crate_material]
type="//rhea/material"
shader="//rhea/shaders/pbr"
texture_basecolor="crate_image"

[crate_mesh]
type="//rhea/mesh"
geometry="./crate.obj"
material="crate_material"
```

For content older than Rhea 0.4.0, also consult the
[v0.4.0 migration guide](MIGRATING_TO_0_4.md) for earlier type-ID changes.
See the [v0.5.0 migration guide](MIGRATING_TO_0_5.md) for additional examples
and C++ API changes required when upgrading to format 2.

There is currently no automatic format migration. Load the migrated world
with the target engine, check resources and rendering, and test scene
transitions and reload before publishing it as compatible.

## Engine versions and published world versions

These are three separate version concepts:

| Version | Example | Meaning |
| --- | --- | --- |
| Engine release | 0.5.0 | Engine code, API, and available features |
| Scene format | 2 | Serialized document compatibility |
| World release | 1.2.0 | Published version of a world's content and assets |

Multiple engine releases can support the same scene format. Multiple
releases of a world can use the same scene format.

For published content, prefer stable, immutable release paths, for example:

```text
worlds/SmallCove/1.0.0/world.scene
worlds/SmallCove/1.1.0/world.scene
```

Keep each release's scenes and assets together and ensure that references to
shared dependencies remain compatible. Do not overwrite a released world
with incompatible content at the same URL, especially where older Ceto
versions that do not check format versions may still use that URL.

A world release manifest and automatic selection of the newest compatible
release are possible future extensions. They are not implemented by the
scene-format loader. Orion continues to resolve ordinary resource URIs; the
format check does not select a different world release or negotiate versions.

## Implementation and tests

- [SceneFormat.h](../Rhea/include/Rhea/Core/SceneFormat.h) defines the version
  constants and supported range.
- [SceneLoader.cpp](../Rhea/src/Core/SceneLoader.cpp) parses and validates
  the serialized format before materialization.
- [SceneFormat.test.cpp](../Rhea/tests/SceneFormat.test.cpp) covers explicit,
  legacy, invalid, and unsupported versions, root metadata, shader
  definitions, and the bundled scene files and templates.

With `RHEA_BUILD_TESTS=ON` and GoogleTest available, build and run the test
target in a configured build directory:

```sh
cmake --build out/build --target rhea_scene_format_test
ctest --test-dir out/build -R "^rhea_scene_format_test$" --output-on-failure
```

Use the actual build directory and, with multi-configuration generators, the
appropriate build and test configuration.
