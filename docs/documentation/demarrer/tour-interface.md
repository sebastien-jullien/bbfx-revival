# Le tour de l'interface

![Les zones de la fenêtre. Chaque numéro est expliqué ci-dessous.](../images/interface_numerotee.webp)
*Les zones de la fenêtre. Chaque numéro est expliqué ci-dessous.*

| N° | Zone | À quoi elle sert |
|---|---|---|
| 1 | **Barre de menus** | Les projets, les panneaux et les réglages. À droite, **Design Mode [F5]** rappelle le mode en cours. |
| 2 | **Presets** | Des effets et des scènes tout prêts. Double-clique sur l'un d'eux, ou fais-le glisser dans la vue 3D ou dans le graphe. |
| 3 | **Viewport** | La vue 3D : la scène comme le public la verra, sans la grille ni les flèches. |
| 4 | **Node Editor** | Le graphe : les objets, les effets et les liens entre eux. |
| 5 | **Inspector** | Les réglages de ce que tu as choisi. |
| 6 | **Timeline** et **Asset Browser** | Le déroulé dans le temps, et la bibliothèque d'objets, de textures et d'effets. Un onglet pour chacun. |
| 7 | **Barre d'état** | La santé du programme, en un coup d'œil. |

## Choisir quelque chose

Un clic sur un objet dans le Viewport, sur un nœud dans le Node Editor ou sur une ligne de la Scene Hierarchy choisit la même chose partout. L'Inspector montre alors ses réglages.

## Afficher, déplacer, fermer un panneau

- Le menu **View** et les touches **F2** à **F9** ouvrent et ferment les panneaux, sauf **F5**, qui passe en [mode Performance](../guide/performance.md). La plupart n'ont pas de croix : le même menu ou la même touche les referme.
- Fais glisser l'onglet d'un panneau pour le poser ailleurs. Des repères montrent où il va se ranger.
- Fais glisser le bord entre deux panneaux pour changer leur taille.
- La place et la taille des panneaux sont gardées d'un lancement à l'autre. En revanche, BBFx s'ouvre toujours avec les mêmes panneaux : rouvre ceux dont tu as besoin.

Pour revenir à la disposition d'origine, ferme BBFx et lance-le une fois avec l'option `--default` : voir [les options de lancement](../reference/ligne-de-commande.md). La scène d'accueil s'ouvre alors à la place de ton projet : retrouve-le dans **File > Recent Projects**.

## Les autres panneaux

Certains panneaux sont fermés au départ. Voici les plus utiles ; [la page des menus](../reference/menus.md) les donne tous.

| Panneau | Ouverture | Utilité |
|---|---|---|
| **Scene Hierarchy** | F8 | La liste des objets, à cacher, verrouiller ou attacher l'un à l'autre. Voir [les objets 3D](../guide/objets-3d.md). |
| **Compositor Stack** | menu View | La chaîne des [effets d'image](../guide/effets-image.md). |
| **Shader Gallery** | menu View | Des [shaders](../guide/shaders.md) à poser sur un objet. |
| **Material Editor** | menu View | Les couleurs des [matières](../guide/matieres-textures.md#fabriquer-une-matière). |
| **Set Editor** | menu View | La [liste du concert](../guide/set-editor.md). |
| **Undo History** | menu View | La liste des dernières actions. Un clic y revient. Voir [annuler](../guide/projets.md#annuler). |
| **Console** | F2 | Des [commandes](../guide/console.md) à taper. |
| **Music** | menu Connect | Le [morceau](../guide/musique.md) et son tempo. |
| **Look** | menu Connect | Le [ton de l'image](../guide/rendu.md). |
| **Performance Meter** | menu Connect | Ce que [coûte](../guide/vitesse.md) chaque partie de la scène. |
| **Learn Panel** | Ctrl+Shift+L | Toutes les entrées de la scène et leurs [liaisons](../guide/midi.md). Sa fenêtre s'appelle **Learn Bindings**. |
| **Effect Rack** | F9 | La liste des nœuds, à allumer et à éteindre d'un clic ou [d'un bouton](../guide/manettes.md#allumer-des-nœuds-avec-un-bouton). |

![Undo History : les actions faites, la plus récente en haut.](../images/p_undo_history.webp)
*Undo History : les actions faites, la plus récente en haut.*

## La barre d'état

De gauche à droite :

| Texte | Sens |
|---|---|
| `60 FPS` | Images par seconde. En concert, vise 60. |
| `12 nodes \| 11 links` | Taille du graphe. |
| `Audio: ON` ou `OFF` | Le graphe contient un `AudioCaptureNode`, ou aucun. `ON` ne prouve pas que le son arrive. |
| `Out: 2` | Nombre de sorties ouvertes. Un clic ouvre **Output Manager**. |
| `[SPT]` `[NDI]` | Partage d'image et envoi NDI. Ils restent éteints : ces envois ne sont pas inclus dans BBFx. |
| `[CLK]` | Horloge MIDI. S'allume avec le tempo quand un `MidiOutputNode` l'envoie. |
| `Plugins: 1/3` | Plugins actifs sur le total. En rouge, avec `(1 failed)` : l'un d'eux est en échec. Un clic ouvre **Plugin Manager**. |
| `MIDI: 1 dev, 4 bind` | Appareils branchés et liaisons. `MIDI: Off` : aucun appareil. |
| `[SCN]` | S'allume en bleu quand un accord a rappelé une [scène de projection](../guide/sorties-mapping.md#retenir-les-réglages-des-zones). |
| `*` | Le projet a des changements non enregistrés. |
| `v3.6.2` | La version de BBFx. |

## L'aide dans le programme

- Laisse la souris sur un réglage de l'Inspector ou sur un bouton du Viewport : une bulle l'explique souvent.
- **Help > Guided Tour** montre un premier show en six étapes : voir [la visite guidée](galerie.md#la-visite-guidée).
- **Help > Keyboard Shortcuts** donne les raccourcis.
- **Ctrl+Shift+P** ouvre [la palette](../guide/plugins.md#la-palette) : tape quelques lettres, choisis avec les flèches, puis appuie sur **Entrée**. Elle ouvre un panneau, ajoute un nœud ou un preset, ou lance une commande.

![La palette de commandes.](../images/palette_commandes.webp)
*La palette de commandes.*
