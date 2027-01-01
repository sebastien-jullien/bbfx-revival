# Le tour de l'interface

![Les zones de la fenêtre. Chaque numéro est expliqué ci-dessous.](../images/interface_numerotee.webp)
*Les zones de la fenêtre. Chaque numéro est expliqué ci-dessous.*

| N° | Zone | À quoi elle sert |
|---|---|---|
| 1 | **Barre de menus** | Les projets, les panneaux et les réglages. À droite, **Mode Création [F5]** rappelle le mode en cours. |
| 2 | **Presets** | Des effets et des scènes tout prêts. Double-clique sur l'un d'eux, ou fais-le glisser dans la vue 3D ou dans le graphe. |
| 3 | **Vue 3D** | La scène comme le public la verra, sans la grille ni les flèches. |
| 4 | **Graphe** | Les objets, les effets et les liens entre eux. |
| 5 | **Inspecteur** | Les réglages de ce que tu as choisi. |
| 6 | **Timeline** et **Ressources** | Le déroulé dans le temps, et la bibliothèque d'objets, de textures et d'effets. Un onglet pour chacun. |
| 7 | **Barre d'état** | La santé du programme, en un coup d'œil. |

## Choisir quelque chose

Un clic sur un objet dans la Vue 3D, sur un nœud dans le Graphe ou sur une ligne des **Objets de la scène** choisit la même chose partout. L'Inspecteur montre alors ses réglages.

## Afficher, déplacer, fermer un panneau

- Le menu **Affichage** et les touches **F2** à **F9** ouvrent et ferment les panneaux, sauf **F5**, qui passe en [mode Performance](../guide/performance.md). La plupart n'ont pas de croix : le même menu ou la même touche les referme.
- Fais glisser l'onglet d'un panneau pour le poser ailleurs. Des repères montrent où il va se ranger.
- Fais glisser le bord entre deux panneaux pour changer leur taille.
- La place et la taille des panneaux sont gardées d'un lancement à l'autre. En revanche, BBFx s'ouvre toujours avec les mêmes panneaux : rouvre ceux dont tu as besoin.

Pour revenir à la disposition d'origine, ferme BBFx et lance-le une fois avec l'option `--default` : voir [les options de lancement](../reference/ligne-de-commande.md). La scène d'accueil s'ouvre alors à la place de ton projet : retrouve-le dans **Fichier > Projets récents**.

## Les autres panneaux

Certains panneaux sont fermés au départ. Voici les plus utiles ; [la page des menus](../reference/menus.md) les donne tous.

| Panneau | Ouverture | Utilité |
|---|---|---|
| **Objets de la scène** | F8 | La liste des objets, à cacher, verrouiller ou attacher l'un à l'autre. Voir [les objets 3D](../guide/objets-3d.md). |
| **Chaîne d'effets** | menu **Affichage** | La chaîne des [effets d'image](../guide/effets-image.md). |
| **Galerie de shaders** | menu **Affichage** | Des [shaders](../guide/shaders.md) à poser sur un objet. |
| **Éditeur de matières** | menu **Affichage** | Les couleurs des [matières](../guide/matieres-textures.md#fabriquer-une-matière). |
| **Set** | menu **Affichage** | La [liste du concert](../guide/set-editor.md). |
| **Historique** | menu **Affichage** | La liste des dernières actions. Un clic y revient. Voir [annuler](../guide/projets.md#annuler). |
| **Console** | F2 | Des [commandes](../guide/console.md) à taper. |
| **Musique** | menu **Connecter** | Le [morceau](../guide/musique.md) et son tempo. |
| **Look** | menu **Connecter** | Le [ton de l'image](../guide/rendu.md). |
| **Performances** | menu **Connecter** | Ce que [coûte](../guide/vitesse.md) chaque partie de la scène. |
| **Liaisons** | Ctrl+Maj+L | Toutes les entrées de la scène et leurs [liaisons](../guide/midi.md). |
| **Rack d'effets** | F9 | La liste des nœuds, à allumer et à éteindre d'un clic ou [d'un bouton](../guide/manettes.md#allumer-des-nœuds-avec-un-bouton). |

![Historique : les actions faites, la plus récente en haut.](../images/p_undo_history.webp)
*Historique : les actions faites, la plus récente en haut.*

## La barre d'état

De gauche à droite :

| Texte | Sens |
|---|---|
| `60 FPS` | Images par seconde. En concert, vise 60. |
| `12 nœuds \| 11 liens` | Taille du graphe. |
| `Entrée son : ON` ou `OFF` | Le graphe contient un nœud **Entrée du son**, ou aucun. `ON` ne prouve pas que le son arrive. |
| `Sorties : 2` | Nombre de sorties ouvertes. Un clic ouvre **Sorties**. |
| `Studio` | Toujours là. Quand [plusieurs ordinateurs](../guide/plusieurs-pc.md) partagent un show, leur liaison s'affiche à côté : `Mène 2 PC` sur celui qui conduit, `Suit` et son nom sur les autres, `Connexion...` pendant le raccordement. Un clic dessus ouvre **Réseau**. |
| `[SPT]` `[NDI]` | Partage d'image et envoi NDI. Ils restent éteints : ces envois ne sont pas inclus dans BBFx. |
| `[CLK]` | Horloge MIDI. S'allume avec le tempo quand un nœud **Sortie MIDI** l'envoie. |
| `Plugins : 1/3` | Plugins actifs sur le total. En rouge, avec `(1 en échec)` : l'un d'eux est en échec. Un clic ouvre **Plugins installés**. |
| `MIDI : 1 appareil, 4 liaisons` | Appareils branchés et liaisons. `MIDI : aucun` : aucun appareil. |
| `[SCN]` | S'allume en bleu quand un accord a rappelé une [scène de projection](../guide/sorties-mapping.md#retenir-les-réglages-des-zones). |
| `*` | Le projet a des changements non enregistrés. |
| `v3.9.0` | La version de BBFx. |

## L'aide dans le programme

- Laisse la souris sur un réglage de l'Inspecteur ou sur un bouton de la Vue 3D : une bulle l'explique souvent.
- **Aide > Visite guidée** montre un premier show en six étapes : voir [la visite guidée](galerie.md#la-visite-guidée).
- **Aide > Raccourcis clavier** donne les raccourcis.
- **Ctrl+I** ouvre [l'assistant](../guide/assistant.md) : pose ta question, ou dis-lui ce que tu veux voir.
- **Ctrl+Maj+P** ouvre [la palette](../guide/plugins.md#la-palette) : tape quelques lettres, choisis avec les flèches, puis appuie sur **Entrée**. Elle ouvre un panneau, ajoute un nœud ou un preset, ou lance une commande.

![La palette de commandes.](../images/palette_commandes.webp)
*La palette de commandes.*
