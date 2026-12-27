# L-System Tree

A branching tree computed from an L-system: axiom `F`, rule `F -> F[+F]F[-F]F`.

## Usage

1. Enable the plugin in the Plugin Manager (Ctrl+Shift+X).
2. In the Presets panel, pick **tree**: it adds the `LSystemTree` node and an object linked to it.

By hand: add an `LSystemTree` node (Scene category) and link its `meshName` output to the
`mesh_source` input of a `SceneObjectNode`.

## Ports of `LSystemTree`

| Port         | Kind   | Range    | Description                          |
|--------------|--------|----------|--------------------------------------|
| `iterations` | input  | 1..5     | Rewriting depth (whole number)       |
| `angle`      | input  | 5..90    | Angle between two branches, degrees  |
| `length`     | input  | 0.1..5   | Length of a segment                  |
| `meshName`   | output | text     | Name of the computed mesh            |

The mesh is computed again only when one of the three inputs changes. Every node has its own.

## Changelog

### 1.1.0
- Each node computes its own tree; the "tree" preset shows it at once.
- The `scene` permission is no longer requested.

### 1.0.0
- First release.
