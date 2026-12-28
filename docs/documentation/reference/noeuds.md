# Tous les nœuds

BBFx 3.6.2 contient **78 types de nœuds**, rangés en 15 catégories. Ce sont les mêmes catégories que dans le menu **Create Node** du Node Editor.

Dans les tableaux de ces pages :

- la **valeur d'office** est celle du nœud qui vient d'être créé ;
- la **plage proposée** est celle du curseur de l'Inspector, ou celle de la piste quand il n'y a pas de curseur. Ce n'est pas une limite : une entrée accepte aussi d'autres nombres ;
- un **lien** ne porte pas de nombre : il désigne un autre nœud ;
- chaque nœud a une entrée `enabled` : à 0, le nœud s'éteint.

## L'horloge

Catégorie **Core** du menu. [Voir la page](noeuds-temps.md).

| Nœud | Rôle |
|---|---|
| [RootTimeNode](noeuds-temps.md#roottimenode) | L'horloge du projet. Il n'y en a qu'une, nommée `time`, que l'on ne supprime pas. Quand un morceau joue, elle suit le morceau. Elle donne le temps et le tempo à tous les autres nœuds. |

## Les signaux

Catégorie **Signal** du menu. [Voir la page](noeuds-signal.md).

| Nœud | Rôle |
|---|---|
| [BeatTriggerNode](noeuds-signal.md#beattriggernode) | Une impulsion à chaque battement, ou à une subdivision du tempo. N'a pas besoin de son : il suit l'horloge du projet. |
| [ControlsNode](noeuds-signal.md#controlsnode) | Les curseurs d'une scène ou d'un effet, réunis au même endroit. Chacun ressort par une sortie du même nom. |
| [DelayNode](noeuds-signal.md#delaynode) | Rend la valeur reçue un peu plus tard. Garde au plus 600 images, soit environ dix secondes à 60 images par seconde. Au-delà, la sortie vaut 0. |
| [EnvelopeFollowerNode](noeuds-signal.md#envelopefollowernode) | Suit un signal avec une montée et une descente douces. |
| [LFONode](noeuds-signal.md#lfonode) | Une oscillation régulière. C'est le moyen le plus simple d'animer une entrée. |
| [RampNode](noeuds-signal.md#rampnode) | Va vers une valeur à vitesse constante, au lieu d'y sauter. |
| [SplitterNode](noeuds-signal.md#splitternode) | Recopie une valeur sur plusieurs sorties. |
| [StepSequencerNode](noeuds-signal.md#stepsequencernode) | Un rythme que tu dessines pas à pas, sur huit pistes. Voir [le séquenceur de pas](../guide/scenes-partition.md#le-séquenceur-de-pas). |
| [TriggerNode](noeuds-signal.md#triggernode) | Surveille une valeur et réagit quand elle franchit un seuil. |

## Les calculs

Catégorie **Math** du menu. [Voir la page](noeuds-calcul.md).

| Nœud | Rôle |
|---|---|
| [MapperNode](noeuds-calcul.md#mappernode) | Change une plage de valeurs en une autre : 0..1 en 20..60, par exemple. |
| [MathNode](noeuds-calcul.md#mathnode) | Une opération entre deux ou trois valeurs. |
| [MixerNode](noeuds-calcul.md#mixernode) | Réunit quatre valeurs en une. |

## La logique

Catégorie **Logic** du menu. [Voir la page](noeuds-logique.md).

| Nœud | Rôle |
|---|---|
| [AccumulatorNode](noeuds-logique.md#accumulatornode) | Ajoute `delta` à un total à chaque image. Sert à compter ou à faire avancer une valeur sans fin. |
| [LuaAnimationNode](noeuds-logique.md#luaanimationnode) | Un nœud dont tu écris le calcul en Lua, directement dans l'Inspector (zone « Lua Source », bouton Apply). Dans un projet reçu, son code [attend ton accord](../guide/projets.md#un-projet-reçu-de-quelquun-dautre). |
| [SubgraphNode](noeuds-logique.md#subgraphnode) | Un point de passage : recopie `in` dans `out`. Sert à garder un graphe lisible ou à préparer un point de branchement. |

## La scène

Catégorie **Scene** du menu. [Voir la page](noeuds-scene.md).

| Nœud | Rôle |
|---|---|
| [BillboardLayerNode](noeuds-scene.md#billboardlayernode) | Un panneau plat dans la scène 3D, qui peut rester tourné vers la caméra. |
| [CameraNode](noeuds-scene.md#cameranode) | Une caméra animée. Elle n'agit que si **View > Use Editor Camera** est décoché. |
| [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode) | Affiche une matière, une texture ou une vidéo sur tout l'écran, par-dessus la scène 3D. |
| [GpuParticleNode](noeuds-scene.md#gpuparticlenode) | Jusqu'à 500 000 particules, calculées par la carte graphique : fumée, étincelles, galaxie, ou une forme qui se compose et se défait. Voir [les particules par centaines de milliers](../guide/essaims-formes.md#des-particules-par-centaines-de-milliers). |
| [LightNode](noeuds-scene.md#lightnode) | Une lampe. Voir [les lumières](../guide/lumieres.md). |
| [LightRigNode](noeuds-scene.md#lightrignode) | Une rampe de projecteurs, jusqu'à seize, qui balaient et s'allument tour à tour. Voir [une rampe de projecteurs](../guide/lumieres.md#une-rampe-de-projecteurs). |
| [MaterialAnimNode](noeuds-scene.md#materialanimnode) | Fait défiler, tourner ou changer de taille la texture d'une matière, sur tous les objets 3D qui la portent. Il règle aussi sa transparence. La matière reprend son allure quand tu éteins ou supprimes le nœud. |
| [MaterialBridgeNode](noeuds-scene.md#materialbridgenode) | Relie un nœud qui produit une image (vidéo, mélange, bruit, spectrogramme…) à un objet 3D, un panneau ou un plein écran. |
| [MaterialNode](noeuds-scene.md#materialnode) | Pose une matière existante sur un objet 3D. Si plusieurs textures ou matières sont reliées au même objet, la dernière reliée l'emporte. |
| [MultiTextureBankNode](noeuds-scene.md#multitexturebanknode) | Plusieurs bancs de 1 à 4 textures, dont on change d'un coup. Chaque place a sa sortie, à relier à un nœud qui prend une image. |
| [ParticleNode](noeuds-scene.md#particlenode) | Un petit système de particules : fumée, feu, neige, étincelles… Pour de grandes quantités, prends un [GpuParticleNode](noeuds-scene.md#gpuparticlenode). Une entrée à -1 prend la valeur du modèle : voir [les particules](../guide/particules.md#les-régler-en-direct). |
| [RibbonNode](noeuds-scene.md#ribbonnode) | Des rubans de lumière qui suivent un chemin, un objet ou des particules. Voir [des rubans](../guide/essaims-formes.md#des-rubans). |
| [SceneNode](noeuds-scene.md#scenenode) | Une scène : un monde à part, avec ses objets, ses lumières et sa caméra. Voir [les scènes](../guide/scenes-partition.md#créer-une-scène). |
| [SceneObjectNode](noeuds-scene.md#sceneobjectnode) | Un objet 3D dans la scène. C'est à lui que l'on relie les effets, les textures et les matières, par sa sortie `entity`. |
| [SculptNode](noeuds-scene.md#sculptnode) | Une forme calculée, qui n'existe dans aucun fichier : gouttes de métal, corail, fractale. Voir [des formes sculptées](../guide/essaims-formes.md#des-formes-sculptées). |
| [ShotNode](noeuds-scene.md#shotnode) | Un plan de caméra : une place, un mouvement et une durée calée sur la musique. Voir [les plans](../guide/cameras.md#les-plans). |
| [SwarmNode](noeuds-scene.md#swarmnode) | Des milliers de copies d'un même objet, rangées en grille, en sphère, en tunnel ou en mot, qui bougent avec la musique. Voir [les essaims](../guide/essaims-formes.md#un-essaim). |
| [TextNode](noeuds-scene.md#textnode) | Un titre en lettres solides, que l'on éclaire et que l'on anime. Voir [un titre en relief](../guide/essaims-formes.md#un-titre-en-relief). |
| [TextureCycleNode](noeuds-scene.md#texturecyclenode) | Une liste de textures qui défile, à la main, au tempo ou au son. |
| [TextureNode](noeuds-scene.md#texturenode) | Pose une texture sur un objet 3D. Si plusieurs textures ou matières sont reliées au même objet, la dernière reliée l'emporte. |
| [TextureSetNode](noeuds-scene.md#texturesetnode) | Des couples « image grise + image couleur + facteur », faits pour nourrir un TextureBlendNode. Reproduit les « Fanions » de 2006. |

## Les déformations et les textures

Catégorie **FX** du menu. [Voir la page](noeuds-effets.md).

| Nœud | Rôle |
|---|---|
| [ColorShiftNode](noeuds-effets.md#colorshiftnode) | Change la couleur de toutes les matières d'un objet. Les couleurs d'origine reviennent quand on le débranche ou qu'on l'éteint. |
| [DeformNode](noeuds-effets.md#deformnode) | Tord, coupe, fait fondre ou éclater l'objet relié, avec la musique. Voir [déformer un objet](../guide/essaims-formes.md#déformer-un-objet). |
| [GrayscaleNode](noeuds-effets.md#grayscalenode) | Fabrique une copie en noir et blanc d'une image ou d'une vidéo. |
| [NoiseTextureNode](noeuds-effets.md#noisetexturenode) | Fabrique une texture de bruit, sans aucun fichier. |
| [PerlinFxNode](noeuds-effets.md#perlinfxnode) | Déforme un objet 3D avec un bruit de Perlin : bosses, pointes, respiration. C'est l'effet signature de BBFx. |
| [ShaderFxNode](noeuds-effets.md#shaderfxnode) | Applique un shader livré ou écrit par toi à un objet 3D. Il passe par-dessus la matière et les images de l'objet. Chaque réglage décimal du shader devient une entrée du nœud. |
| [SpectrogramTextureNode](noeuds-effets.md#spectrogramtexturenode) | Dessine le son en image : les fréquences dans une direction, le temps dans l'autre. Sans son relié, un signal d'essai s'affiche. Pour voir le morceau du projet, mets l'AudioCaptureNode sur `music`. |
| [TextureBlendNode](noeuds-effets.md#textureblendnode) | Mélange deux textures A et B à travers un masque, avec défilement, rotation et taille pour chacune. C'est le « TextureFader » de 2006. Si une image manque, le nœud affiche `texture not found` avec son nom et garde l'image d'avant. |
| [TextureBlitterNode](noeuds-effets.md#textureblitternode) | Remplit une texture d'une couleur ou d'un motif simple. Aucun autre nœud ne peut la lire : elle ne sert qu'aux scripts Lua. |
| [TextureFeedbackNode](noeuds-effets.md#texturefeedbacknode) | Garde l'image précédente et la redessine en la zoomant, la tournant ou la décalant : traînées et tunnels. |
| [WaveVertexShader](noeuds-effets.md#wavevertexshader) | Fait onduler l'objet relié, comme un drapeau ou une nageoire. L'onde court le long de son axe X. Un même nœud peut en déformer plusieurs. |

## Les animations

Catégorie **Animation** du menu. [Voir la page](noeuds-animation.md).

| Nœud | Rôle |
|---|---|
| [AnimationStateNode](noeuds-animation.md#animationstatenode) | Joue une animation enregistrée dans un fichier 3D à squelette (`ninja.mesh`, `robot.mesh`, `fish.mesh`). |

## Les couleurs

Catégorie **Color** du menu. [Voir la page](noeuds-couleurs.md).

| Nœud | Rôle |
|---|---|
| [PaletteNode](noeuds-couleurs.md#palettenode) | Trois couleurs accordées, tirées de quatre palettes. Voir [des couleurs qui vont ensemble](../guide/rendu.md#des-couleurs-qui-vont-ensemble). |

## Le lieu, le ciel et la brume

Catégorie **Environment** du menu. [Voir la page](noeuds-environnement.md).

| Nœud | Rôle |
|---|---|
| [EnvironmentNode](noeuds-environnement.md#environmentnode) | Un lieu autour de la scène : il l'éclaire, se reflète dans les matières et peut poser un sol. Voir [éclairer avec un lieu](../guide/rendu.md#éclairer-avec-un-lieu). |
| [FogNode](noeuds-environnement.md#fognode) | De l'air dans l'image : un brouillard qui cache les objets lointains, une brume au sol, des faisceaux visibles. Voir [la brume](../guide/rendu.md#la-brume). |
| [SkyboxNode](noeuds-environnement.md#skyboxnode) | Le fond de la scène : une couleur, un dégradé ou un ciel complet. |

## Les effets d'image

Catégorie **PostProcess** du menu. [Voir la page](noeuds-image.md).

| Nœud | Rôle |
|---|---|
| [CompositorNode](noeuds-image.md#compositornode) | L'ancien nom du PostProcessNode, gardé pour les projets existants. Mêmes réglages et même résultat. |
| [PostProcessNode](noeuds-image.md#postprocessnode) | Un effet appliqué à toute l'image : flou, kaléidoscope, vieille télé… Les entrées changent avec l'effet choisi : voir [les effets d'image](effets-image.md). |

## Le son

Catégorie **Audio** du menu. [Voir la page](noeuds-audio.md).

| Nœud | Rôle |
|---|---|
| [AudioAnalyzerNode](noeuds-audio.md#audioanalyzernode) | Mesure le son : niveau général et huit bandes de fréquences. Un AudioCaptureNode est ajouté d'office s'il n'y en a pas. |
| [AudioCaptureNode](noeuds-audio.md#audiocapturenode) | Écoute l'entrée son choisie dans le système, ou le morceau du projet, et la donne aux autres nœuds audio. |
| [BandSplitNode](noeuds-audio.md#bandsplitnode) | Résume les huit bandes de l'analyseur en trois niveaux adoucis : graves, médiums, aigus. L'analyseur est ajouté et branché d'office. |
| [BeatDetectorNode](noeuds-audio.md#beatdetectornode) | Repère les battements dans le son et mesure le tempo. Un analyseur et une capture sont ajoutés d'office. |
| [MusicNode](noeuds-audio.md#musicnode) | Le morceau du projet, en nombres : ses coups, ses niveaux, ses sections. Voir [relier la musique au graphe](../guide/musique.md#relier-la-musique-au-graphe). |

## La vidéo

Catégorie **Video** du menu. [Voir la page](noeuds-video.md).

| Nœud | Rôle |
|---|---|
| [TheoraClipNode](noeuds-video.md#theoraclipnode) | Lit une vidéo (.ogv ou .ogg) et en fait une matière. Voir [la vidéo](../guide/video.md). |
| [VideoCrossfadeNode](noeuds-video.md#videocrossfadenode) | Passe en fondu d'une vidéo à une autre. Avec une seule vidéo reliée, elle sert des deux côtés. |
| [VideoLibraryNode](noeuds-video.md#videolibrarynode) | Une liste de vidéos dont on change en direct. |
| [VideoSlicerNode](noeuds-video.md#videoslicernode) | Ne joue qu'un morceau d'une vidéo, ou suit une position donnée par une manette ou un curseur (scratch). |

## Les entrées (MIDI, OSC, DMX, manettes)

Catégorie **Input** du menu. [Voir la page](noeuds-entrees.md).

| Nœud | Rôle |
|---|---|
| [ArtnetInputNode](noeuds-entrees.md#artnetinputnode) | Reçoit des canaux DMX envoyés par une console de lumière, par le réseau (Art-Net). |
| [GamepadNode](noeuds-entrees.md#gamepadnode) | Toutes les commandes d'une manette, en sorties. Les boutons valent 0 ou 1, les sticks vont de -1 à 1, les gâchettes de 0 à 1. |
| [JoystickRouterNode](noeuds-entrees.md#joystickrouternode) | Combine un bouton et un axe de manette : l'axe ne passe que si le bouton le permet. |
| [MidiInputNode](noeuds-entrees.md#midiinputnode) | Reçoit les notes, les boutons et le tempo d'un appareil MIDI. |
| [OscInputNode](noeuds-entrees.md#oscinputnode) | Reçoit des messages OSC : tablette, TouchOSC, autre logiciel. Voir [les messages OSC](osc.md). |

## Les envois (MIDI, OSC, DMX, partage d'image)

Catégorie **Output** du menu. [Voir la page](noeuds-envois.md).

| Nœud | Rôle |
|---|---|
| [ArtnetOutputNode](noeuds-envois.md#artnetoutputnode) | Commande des projecteurs DMX par le réseau (Art-Net), au plus 44 fois par seconde. |
| [ArtnetVideoMapperNode](noeuds-envois.md#artnetvideomappernode) | Envoie une image sur un mur ou un ruban de LED, par Art-Net. Chaque univers porte jusqu'à 170 LED RGB. |
| [MidiOutputNode](noeuds-envois.md#midioutputnode) | Envoie des notes, des contrôleurs ou une horloge à un appareil MIDI. |
| [NdiOutputNode](noeuds-envois.md#ndioutputnode) | Prévu pour envoyer l'image sur le réseau en NDI. **NDI n'est pas inclus dans BBFx** : rien ne part, et le nœud l'écrit dans l'Inspector. |
| [OscOutputNode](noeuds-envois.md#oscoutputnode) | Envoie jusqu'à huit valeurs en OSC, quand elles changent. |
| [SpoutOutputNode](noeuds-envois.md#spoutoutputnode) | Prévu pour partager l'image avec les autres logiciels du même ordinateur, par Spout. **Le partage d'image n'est pas inclus dans BBFx** : rien ne part, et le nœud l'écrit dans l'Inspector dès que tu l'allumes. Éteint d'office. |
| [TextureShareOutputNode](noeuds-envois.md#textureshareoutputnode) | Prévu pour partager l'image avec les autres logiciels du même ordinateur, comme le SpoutOutputNode. **Le partage d'image n'est pas inclus dans BBFx** : rien ne part. Éteint d'office. |

## Les sorties (déformation et raccord)

Catégorie **Stage** du menu. [Voir la page](noeuds-sorties.md).

| Nœud | Rôle |
|---|---|
| [BlendNode](noeuds-sorties.md#blendnode) | Règle depuis le graphe les bords fondus d'une sortie, pour raccorder deux projecteurs. N'agit que si **Enable Blend** est coché pour cette sortie, dans l'Output Manager. |
| [WarpNode](noeuds-sorties.md#warpnode) | Déplace les quatre coins d'une sortie depuis le graphe, pour animer une déformation. 0 et 1 sont les bords de l'image. N'agit que si **Enable Warp** est coché pour cette sortie, dans l'Output Manager. |
