# Écrire un shader

Un shader de BBFx est un fichier GLSL. Le plus simple est un `.frag`, qui choisit la couleur de chaque point.

## Un exemple complet

Des anneaux qui partent du centre :

```glsl
#version 330 core
in vec2 oUv0;
out vec4 fragColour;

uniform float time;
uniform float rings;  // def 6.0
uniform float speed;  // def 1.0
uniform float hue;    // def 0.55

vec3 colour(float h) { return 0.5 + 0.5 * cos(6.28318 * (h + vec3(0.0, 0.33, 0.67))); }

void main() {
    float d = length(oUv0 - 0.5);
    float wave = 0.5 + 0.5 * sin(d * rings * 6.28318 - time * speed * 3.0);
    fragColour = vec4(colour(hue + d) * wave, 1.0);
}
```

- `oUv0` : la place du point sur la surface, de 0 à 1.
- `time` : les secondes écoulées depuis la création du nœud, comptées par BBFx. L'entrée `time` du nœud s'y ajoute ; reliée, elle prend sa place.
- `time_speed` : le temps multiplié par l'entrée `speed`. Emploie-le à la place de `time * speed` : quand la vitesse change en direct, l'image ne saute pas. BBFx le donne, ce n'est pas un réglage.
- `cameraPosition`, `lightPosition`, `lightDirection`, `lightDiffuse`, `world`, `view` et `projection` sont donnés aussi, dans les deux programmes.
- Chaque autre `uniform float` devient une **entrée** du nœud, avec son curseur.
- `// def 6.0`, sur la même ligne, donne sa valeur de départ. Sans ce commentaire, elle est de 0.
- N'écris pas `uniform float rings = 6.0;` : BBFx ne verrait pas ce réglage.
- Un `uniform vec2`, `vec3` ou `vec4` donne une entrée par composante : `offset.x`, `offset.y`… Elles partent de 0.
- Les noms `enabled`, `dt` et `entity` sont ceux d'entrées du nœud : un réglage ne peut pas les prendre, et le nœud le dit.
- Les noms `bass`, `mid` et `high` sont réservés au son : sans lien, ils battent au tempo.
- `uniform sampler2D tex0;` donne l'image de l'objet, celle de sa matière ou d'un `TextureNode`. Lis-la avec `texture(tex0, oUv0)`. Un objet sans image donne du blanc.

## Où le mettre

Un shader livré avec BBFx va dans `resources/shaders`. Un shader à toi va dans un **plugin**.

1. Dans la [console](../guide/console.md) (F2), l'assistant en fabrique un tout prêt, avec cet exemple :

```lua
dbg.plugin_new_wizard("mon-nom.anneaux", "shader")
```

2. Allume le plugin dans **Plugins > Gérer...**, puis double-clique sur son preset `my-shader`, dans le groupe **Plugins** du panneau **Presets**.
3. Modifie `my_shader.frag` dans le dossier du plugin.
4. Pour voir le changement, supprime les nœuds du preset, puis ajoute-le de nouveau : un shader est lu à la création de son nœud.

## Les autres sortes

| Fichier | Rôle |
|---|---|
| `.vert` | Déplace les points d'un objet. |
| `.frag` pour un objet | Peint une surface. |
| `.frag` pour l'image | Un effet d'image. Il lit la scène dans `tex0`. |

Un effet d'image demande deux gestes de plus, et une compilation, pour que le `PostProcessNode` le propose :

1. déclare sa matière `BBFx/MonEffet`, avec ses valeurs de départ, dans `resources/materials/scripts/bbfx_compositors.material` ;
2. ajoute `MonEffet` à `getAvailableEffects`, dans `src/fx/PostProcessEffect.cpp`.

Regarde `twist.vert` pour une déformation, `plasma.frag` pour une surface et `kaleidoscope.frag` pour un effet d'image. Tous sont dans [la référence](../reference/shaders.md).

> Une erreur dans un shader s'affiche dans le journal `bbfx.log` avec son numéro de ligne.
