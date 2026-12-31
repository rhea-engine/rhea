# Migrating to Rhea v0.5.0

This guide describes the changes required when upgrading a Rhea v0.4.0
application or world to v0.5.0. If your content predates v0.4.0, first review
the [v0.4 migration guide](MIGRATING_TO_0_4.md), especially the core type IDs.

## 1. Migrate scene and shader definitions

Rhea v0.5.0 introduces explicit format version 2. Review the material and resource
changes below before adding `format_version=2` to each root section:

```ini
[scene]
format_version=2
type="//rhea/scene"
```

This applies to resource libraries, referenced scenes, and Rhea `.shader`
descriptors as well as entry scenes. Preserve the existing root type and other
properties. Do not add the declaration to OBJ, glTF, GLSL, or HLSL files.

Explicit format 1 and later unsupported formats are rejected. Definitions
without a version remain loadable with a warning, but may use obsolete
properties. Changing the version number alone does not migrate a definition.
See [Scene format and compatibility](SCENE_FORMAT.md).

## 2. Replace mesh material shortcuts

**Before (v0.4.0):**

```ini
[crate_image]
type="//rhea/image"
path="./crate.png"

[crate_mesh]
type="//rhea/mesh"
geometry="./crate.obj"
shader="//rhea/shaders/pbr"
texture="crate_image"
```

**After (v0.5.0):**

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
roughness=0.8
metallic=0.0

[crate_mesh]
type="//rhea/mesh"
geometry="./crate.obj"
material="crate_material"
```

Move the old mesh `shader`, `texture`, `diffuse_tex`, and `normal_tex`
properties to the material. For the built-in standard and PBR shaders,
the base-color image uses `texture_basecolor` and the normal map uses
`texture_normalmap`. The PBR shader also exposes `texture_metallicroughness`
and `texture_emissive`. Choose properties according to the selected shader;
the old per-submesh texture lists have no direct one-to-one replacement.

For a model with its own imported materials, omit `material` to preserve
those materials. An explicit mesh material overrides imported submesh
materials. A mesh without an applicable material uses the PBR fallback;
if your world relied on the previous fallback appearance, assign an explicit
material and shader. A standalone `Material` without a shader declaration
still defaults to the standard shader.

To override the shared mesh material on an individual item, add a material
reference to its mesh component. For example, with the referenced resources
in the applicable scene instance:

```ini
[crate]
type="//rhea/item"

[crate/mesh]
type="//rhea/mesh_component"
meshRef="crate_mesh"
materialRef="crate_material"
```

The existing item-level `mesh` shortcut remains available; use an explicit
mesh component when you need the component's `materialRef` override.

In C++, replace `Mesh::setTextureRef()` and `Mesh::setShaderRef()` with
configuration of a `Material`. Set its `material` resource reference during
mesh setup or assign a resolved material with `Mesh::setMaterial()`; for an
instance-specific override use `MeshComponent::setMaterialRef()`.

## 3. Simplify Wavefront resources

The `//meworla/wavefront` alias and the old OBJ wrapper properties are removed.

**Before:**

```ini
[crate_obj]
type="//meworla/wavefront"
path="./crate.obj"
material="./crate.mtl"

[crate_mesh]
type="//rhea/mesh"
geometry="crate_obj"
```

**After:**

```ini
[crate_mesh]
type="//rhea/mesh"
geometry="./crate.obj"
```

Ensure the OBJ contains the appropriate `mtllib crate.mtl` directive and
the MTL refers to its textures using paths relative to the material library.
The runtime loads those dependencies through the resource system. Keep the
files together when moving a model; if an OBJ refers to multiple material
libraries, keep them in the same directory because the loader uses the first
library's directory as the texture base. If a separate Rhea material is required,
use the explicit material reference shown in section 2 rather than redirecting
the OBJ's MTL from a scene declaration.

## 4. Update custom shader inputs

Shader definitions can now explicitly declare the type and default of each
additional material input in the pixel or vertex shader.

For example, these fields can be added to an existing shader's root section
(the shader code and input layout must match):

```ini
material_slots_ps=("ROUGHNESS", "Tint")
type_roughness="float"
default_roughness=0.8
type_tint="color"
default_tint=(1.0, 1.0, 1.0, 1.0)
```

Vertex inputs use `material_slots_vs`. The supported types are `float`,
`vector2`, `vector4`, `int`, and `color`. Material property names use the
lowercase slot name (such as `roughness` or `tint`); texture references use
`texture_` followed by the lowercase texture-slot name.

Existing custom slots without explicit types use their stage's fallback type
(`float` for pixel inputs, `vector2` for vertex inputs); specify the intended
type and default instead of relying on implicit values. Review the defaults
and the actual GPU constant-buffer layout. Values that cannot be normalized
are not applied; invalid shader defaults produce a warning and fall back to
the default for the input type.

For programmatic materials, `Material::setShader()` resets slot storage and
applies shader defaults when switching to a different shader. Apply explicit
values and textures after setting the shader. `Shader::getInputSlot()`,
`getInputSlotVS()` and `getTextureSlots()` expose the slot metadata without
requiring a compiled GPU shader.

## 5. Review resource references and custom loaders

Resource reference resolution uses a `ResourceContext` and shared UnitTree
path helpers. Review declarations, particularly when resources live in
separate libraries or are loaded during scene reload.

| Reference | Meaning |
| --- | --- |
| `crate_material` | Unit name/path in the current scene instance |
| `./models/crate.obj` | File relative to the source document's directory |
| `/resources/crate_mesh` | Resource relative to the project/context root |
| `//rhea/shaders/pbr` | Absolute realm resource reference |
| `realm://other-world/assets/crate.glb` | Explicit realm resource URI |

Use `./` for a source-relative file in a serialized reference. Do not serialize
session-specific staging paths or generated project-realm IDs. Use
`UnitTree::resolve()` with the reference's context rather than building
physical UnitTree paths manually. See `ResourceContext.h` and
`ResourceTreePath.h` for the normalization and lookup rules.

The `Component::resolveReferences()` override now takes a `ResourceContext`:

```cpp
// Before
void resolveReferences(const std::string& context_root,
                       const std::string& source_root) override;

// After
void resolveReferences(const rhea::ResourceContext& context) override;
```

Forward the context to the base class and use it to normalize custom resource
references. Retain registered `Ref<T>` properties and their `ResourceUsage`
settings. Loader registration now requires the resource type ID:

```cpp
// Before
resource_loader->registerLoader<MyLoader>(mime_type);

// After
resource_loader->registerLoader<MyLoader>(mime_type, "//myapp/my_resource");
```

An optional third argument inspects direct external dependencies from an
`std::istream`. `ResourceLoader::findLoader(mime_type)` returns the registered
loader metadata. Dependency inspection does not recursively resolve or copy
files; an importing application is responsible for that work.

Custom root types can use `RECLASS_ROOT`. `Component` itself now uses that
mechanism; code directly constructing a `Component` must provide the type ID
as well as its name. Registered resource-property metadata is now exposed to
reflection, so avoid maintaining a second conflicting type declaration.

## 6. Update custom input and GUI code

- `psio::KeyInputEvent::set()` takes logical and physical `psio::Key` values;
  use `getKey()` and `getPhysicalKey()` instead of the removed `getKeyCode()`
  and `getCode()`. Backend-specific hardware translation is no longer
  exposed through `hwKey()` and `initHwKey()` in `Keyboard.h`.
- Rhea `InputEvent::key` represents the logical key and `physical_key`
  represents its physical position. Use `isPhysicalKeyPressed()` for
  position-based shortcuts. Text is delivered through a separate text-input
  event in `text`; do not derive typed characters from key events or use the
  removed `codepoint` field.
- Both Win32 and SDL provide 120 wheel units per notch. Use
  `InputEvent::wheelYSteps()` for notch-relative movement rather than treating
  the raw SDL delta as whole steps.
- `TextInput` distinguishes live `change` from `commit` (including finishing
  editing). Use the commit event for persistent edits and the change event
  for previews; check custom focus and keyboard handlers.
- `ListWidget::addItem(text, value)` still works. Custom list implementations
  can use `ListItemData`, `setItems()`, and `setItemContentFactory()`.
  `setItems()` preserves selection by stable, unique value. Subclasses or
  callers of the old `onSelected`, `onActivated`, and `onMouseClicked`
  methods must use `onItemSelected`, `onItemActivated`, and `onItemClicked`.
- Review GUI styles for multiple classes, pseudo-class precedence, inherited
  colors and fonts, visible layout-widget backgrounds, and clipping.

For offscreen rendering, `poseidon::Viewport::enableOffscreen()` and
`resizeOffscreen()` provide a sampleable color texture through
`getColorTexture()`. Do not keep a raw backend attachment across a resize;
use the viewport's stable texture wrapper and check `isColorTextureYFlipped()`.
See the [render-to-texture sample](../Poseidon/Samples/README.md).

## 7. Verify and publish migrated content

1. Rebuild the application against v0.5.0 from a clean build directory.
2. Update all scenes, resource libraries, and shader definitions together.
3. Check imported geometry, material overrides, shader defaults, and texture
   references on the graphics backends required by your application.
4. Test level changes, reload, input, and GUI interactions with the migrated
   content. Check the log for missing resources and unsupported format versions.
5. Retain the previous published content at a separate address if older clients
   still need it. Use a new versioned directory or explicit entry-scene URL for
   format 2 content; v0.5.0 does not select world releases automatically.

See the [v0.5.0 release notes](releases/v0.5.0.md) for the complete overview.
