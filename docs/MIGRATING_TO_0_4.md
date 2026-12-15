# Migrating to Rhea v0.4.0

## Scene files

Update the `type=` declarations in entry scenes, referenced scenes, resource libraries, and shader descriptors. Update the entire world together. A world whose entry scene is already migrated can still fail while loading a referenced scene.

| Previous type ID | v0.4 type ID |
|---|---|
| `//core/types/unit` | `//rhea/unit` |
| `//meworla/world` | `//rhea/world` |
| `//meworla/scene` | `//rhea/scene` |
| `//meworla/sceneresource` | `//rhea/scene_resource` |
| `//meworla/sceneinstance` | `//rhea/scene_instance` |
| `//meworla/entrypoint` | `//rhea/entry_point` |
| `//meworla/area` | `//rhea/area` |
| `//meworla/areacomponent` | `//rhea/area_component` |
| `//meworla/avatar` | `//rhea/avatar` |
| `//meworla/item` | `//rhea/item` |
| `//meworla/transform` | `//rhea/transform` |
| `//meworla/camera` | `//rhea/camera` |
| `//meworla/lighting` | `//rhea/lighting` |
| `//meworla/directionallight` | `//rhea/directional_light` |
| `//meworla/resources` | `//rhea/resources` |
| `//meworla/resourcelibrary` | `//rhea/resource_library` |
| `//meworla/texture`, `//meworla/image` | `//rhea/image` |
| `//meworla/cubemap` | `//rhea/cube_map` |
| `//meworla/mesh` | `//rhea/mesh` |
| `//meworla/meshcomponent` | `//rhea/mesh_component` |
| `//meworla/material` | `//rhea/material` |
| `//meworla/shader` | `//rhea/shader` |
| `//meworla/physicsdatacomponent` | `//rhea/physics_data_component` |
| `//meworla/collidercomponent` | `//rhea/collider_component` |

The table covers common world assets. For a type outside it, check the current registration. Fabric types such as `//meworla/planemesh`, `//meworla/spectator`, and `//meworla/skybox` retain their IDs. Of the two shader strings below, the first declares a type and the second references a built-in asset.

```ini
type="//rhea/shader"
shader="//rhea/shaders/water"
```

Image resources use `type="//rhea/image"`. Materials still refer to an image through fields such as `texture=` or `texture_basecolor=`.

## C++ applications

- **Header paths.** Include `<Rhea/World/World.h>`, `<Rhea/World/WorldService.h>`, or `<Rhea/World/SceneEntryPoint.h>` in place of the corresponding `Rhea/Core/` headers.
- **CMake.** Link to `Rhea::Core`. The standalone `RheaResources` target has been folded into it.
- **Resource loading.** Get the `ResourceService` from `Application` and call `loadResource(id, handler)`. Loader selection uses the resource's MIME type. Remove the old type-name argument from load calls, `ResourceList::push`, resource references, and resource-property registration. Preserve each reference's `ResourceUsage` setting.
- **Service registration.** Pass a `std::unique_ptr<Service>` for an already configured service or use `registerService<T>(name, ...)` to construct it and run `setup(this)`. Register services before `Application::setup()` runs their `onInit()` hooks. `getService()` returns a borrowed pointer.

See the [v0.4.0 release notes](releases/v0.4.0.md) for the Ceto and engine changes.
