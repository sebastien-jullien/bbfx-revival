# bbfx-community-plugins

Official community plugin registry for [BBFx](https://github.com/sebastien-jullien/bbfx-revival).

Browse plugins in-app via **Plugins → Community Browser** (Ctrl+Shift+C).
Contribute a plugin by opening a pull request against this repository:
[CONTRIBUTING.md](CONTRIBUTING.md) gives the steps.

## Repository layout

```
bbfx-community-plugins/
├── README.md                       This file.
├── CONTRIBUTING.md                 PR workflow + plugin format.
├── LICENSE                         MIT.
├── index.json                      Master index consumed by BBFx Studio.
├── schema/
│   └── manifest.schema.json        JSON Schema for plugin manifests.
├── plugins/
│   └── <plugin-id>/
│       ├── manifest.json           Required — plugin metadata + perms.
│       ├── init.lua                Required — entry point.
│       ├── README.md               Plugin description, shown by BBFx.
│       ├── thumbnail.png           (optional) 256×256 picture, for this repository.
│       └── <resources...>          shaders / textures / etc.
├── packages/                       Archives BBFx downloads, written by the CI.
└── .github/workflows/
    └── validate.yml                CI: checks every PR, then writes packages/ and index.json.
```

## Index format

`index.json` is the single source of truth consumed by BBFx's
Community Browser. CI regenerates it on merge to `main`; contributors
do not edit it directly.

```json
{
  "version": 1,
  "updatedAt": "2026-04-18T09:00:00Z",
  "plugins": [
    {
      "id": "sjullien.plasma-wave",
      "name": "Plasma Wave",
      "version": "1.0.0",
      "author": "sjullien",
      "category": "Geometry",
      "tags": ["audio-reactive", "generative"],
      "description": "Audio-reactive plasma wave shader.",
      "license": "MIT",
      "bbfx_version": ">=3.5",
      "permissions": [],
      "readmeUrl": "https://raw.githubusercontent.com/<owner>/<repository>/main/plugins/sjullien.plasma-wave/README.md",
      "downloadUrl": "https://raw.githubusercontent.com/<owner>/<repository>/main/packages/sjullien.plasma-wave-1.0.0.zip",
      "sha256": "<64 hexadecimal digits: the SHA-256 of this archive>",
      "rating": 0,
      "installs": 0
    }
  ]
}
```

BBFx installs a plugin only if `downloadUrl` is a full `https` address and `sha256` the
fingerprint of the archive it gives. It checks both, shows the permissions, then asks.

## Install a plugin manually

1. Download its archive from `packages/`.
2. Drop the `.zip` on the window of BBFx Studio, read the permissions it asks for, then
   choose **Install**.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Summary:

- Plugin id : kebab-case, exactly one dot (e.g. `author.plugin-name`).
- Manifest must validate against `schema/manifest.schema.json`.
- **File → Export Plugin** in BBFx Studio writes a ready plugin from a scene, a selection of
  nodes or a set of outputs.
- A GitHub Action validates every PR: its log names the broken field of an invalid manifest.
