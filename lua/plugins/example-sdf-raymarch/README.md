# SDF Raymarch

Two blended spheres, a box or a torus, described by signed distance fields
(`bbfx.sdf`). The plugin shows two ways to draw them:

- **as a mesh**: the `SDFRaymarch` node computes it, and it is lit and deformed like any object;
- **with a shader**: `shaders/sdf_raymarch.frag` follows one ray per pixel, without any mesh.

## Usage

1. Enable the plugin in the Plugin Manager (Ctrl+Shift+X).
2. In the Presets panel, pick **sdf_mesh** (mesh) or **raymarch** (shader).

By hand: link the `meshName` output of an `SDFRaymarch` node (Geometry category) to the
`mesh_source` input of a `SceneObjectNode`; or give `sdf_raymarch.frag` to a `ShaderFxNode`.

## Ports of `SDFRaymarch`

| Port       | Kind   | Range    | Description                                   |
|------------|--------|----------|-----------------------------------------------|
| `shape`    | input  | 0..2     | 0 = two spheres, 1 = box, 2 = torus           |
| `softness` | input  | 0.01..1  | How much the two spheres melt into each other |
| `meshName` | output | text     | Name of the computed mesh                     |

## Settings of the shader

| Setting    | Default | Description                             |
|------------|---------|-----------------------------------------|
| `shape`    | 0       | Same values as above                    |
| `softness` | 0.3     | Same as above                           |
| `eye`      | 2.5     | Distance of the camera                  |
| `spin`     | 0.5     | Rotation, in turns per ten seconds      |

No permission is requested.
