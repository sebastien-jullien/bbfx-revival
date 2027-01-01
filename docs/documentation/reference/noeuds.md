# Tous les nœuds

BBFx 3.9.0 contient **93 types de nœuds**, rangés en 16 catégories. Ce sont les mêmes catégories que dans le menu **Créer un nœud** du graphe.

Chaque nœud, chaque entrée et chaque réglage a deux noms : celui de l'écran, et un nom technique, le même dans toutes les langues. C'est le nom technique qui est gardé dans les projets et qui sert en Lua, en OSC et dans la console. L'Inspecteur le montre quand la souris reste sur le nom.

Dans les tableaux de ces pages :

- la **valeur d'office** est celle du nœud qui vient d'être créé ;
- la **plage proposée** est celle du curseur de l'Inspecteur, ou celle de la piste quand il n'y a pas de curseur. Ce n'est pas une limite : une entrée accepte aussi d'autres nombres ;
- un **lien** ne porte pas de nombre : il désigne un autre nœud ;
- chaque nœud a une entrée **Allumé** (`enabled`) : à 0, le nœud s'éteint.

## L'horloge

Catégorie **Base** du menu. [Voir la page](noeuds-temps.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Horloge](noeuds-temps.md#horloge-roottimenode) | `RootTimeNode` | L'horloge du projet. Il n'y en a qu'une, nommée `time`, que l'on ne supprime pas. Quand un morceau joue, elle suit le morceau. Elle donne le temps et le tempo à tous les autres nœuds. |

## Les signaux

Catégorie **Signaux** du menu. [Voir la page](noeuds-signal.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Commandes](noeuds-signal.md#commandes-controlsnode) | `ControlsNode` | Les curseurs d'une scène ou d'un effet, réunis au même endroit. Chacun ressort par une sortie du même nom. |
| [Déclencheur](noeuds-signal.md#déclencheur-triggernode) | `TriggerNode` | Surveille une valeur et réagit quand elle franchit un seuil. |
| [Déclencheur au battement](noeuds-signal.md#déclencheur-au-battement-beattriggernode) | `BeatTriggerNode` | Une impulsion à chaque battement, ou à une subdivision du tempo. N'a pas besoin de son : il suit l'horloge du projet. |
| [LFO](noeuds-signal.md#lfo-lfonode) | `LFONode` | Une oscillation régulière. C'est le moyen le plus simple d'animer une entrée. |
| [Rampe](noeuds-signal.md#rampe-rampnode) | `RampNode` | Va vers une valeur à vitesse constante, au lieu d'y sauter. |
| [Répartiteur](noeuds-signal.md#répartiteur-splitternode) | `SplitterNode` | Recopie une valeur sur plusieurs sorties. |
| [Retard](noeuds-signal.md#retard-delaynode) | `DelayNode` | Rend la valeur reçue un peu plus tard, d'une minute au plus. |
| [Séquenceur](noeuds-signal.md#séquenceur-stepsequencernode) | `StepSequencerNode` | Un rythme que tu dessines pas à pas, sur huit pistes. Voir [le séquenceur de pas](../guide/scenes-partition.md#le-séquenceur-de-pas). |
| [Suiveur d'enveloppe](noeuds-signal.md#suiveur-denveloppe-envelopefollowernode) | `EnvelopeFollowerNode` | Suit un signal avec une montée et une descente douces. |

## Les calculs

Catégorie **Calcul** du menu. [Voir la page](noeuds-calcul.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Calcul](noeuds-calcul.md#calcul-mathnode) | `MathNode` | Une opération entre deux ou trois valeurs. |
| [Conversion de plage](noeuds-calcul.md#conversion-de-plage-mappernode) | `MapperNode` | Change une plage de valeurs en une autre : 0..1 en 20..60, par exemple. |
| [Mélangeur](noeuds-calcul.md#mélangeur-mixernode) | `MixerNode` | Réunit quatre valeurs en une. |

## La logique

Catégorie **Logique** du menu. [Voir la page](noeuds-logique.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Accumulateur](noeuds-logique.md#accumulateur-accumulatornode) | `AccumulatorNode` | Ajoute `delta` à un total à chaque image. Sert à compter ou à faire avancer une valeur sans fin. |
| [Code Lua](noeuds-logique.md#code-lua-luaanimationnode) | `LuaAnimationNode` | Un nœud dont tu écris le calcul en Lua, directement dans l'Inspecteur. **Appliquer** met le calcul en marche. Dans un projet reçu, son code [attend ton accord](../guide/projets.md#un-projet-reçu-de-quelquun-dautre). |
| [Sous-graphe](noeuds-logique.md#sous-graphe-subgraphnode) | `SubgraphNode` | Un point de passage : recopie `in` dans `out`. Sert à garder un graphe lisible ou à préparer un point de branchement. |

## La scène

Catégorie **Scène** du menu. [Voir la page](noeuds-scene.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Animation de matière](noeuds-scene.md#animation-de-matière-materialanimnode) | `MaterialAnimNode` | Fait défiler, tourner ou changer de taille la texture d'une matière, sur tous les objets 3D qui la portent. Il règle aussi sa transparence. La matière reprend son allure quand tu éteins ou supprimes le nœud. |
| [Appareils de lumière](noeuds-scene.md#appareils-de-lumière-fixturenode) | `FixtureNode` | Des appareils de lumière du même modèle : lyres, PAR, découpes, barres, tubes, panneaux. BBFx montre leur corps, leur faisceau et la lumière qu'ils posent sur le décor, et compte leurs canaux DMX. Leur lumière demande le rendu à grande dynamique. Rien ne part vers de vrais appareils tant que tu ne l'as pas accordé dans le panneau Lumières. |
| [Banque de textures](noeuds-scene.md#banque-de-textures-multitexturebanknode) | `MultiTextureBankNode` | Plusieurs bancs de 1 à 4 textures, dont on change d'un coup. Chaque place a sa sortie, à relier à un nœud qui prend une image. |
| [Billboard](noeuds-scene.md#billboard-billboardlayernode) | `BillboardLayerNode` | Un panneau plat dans la scène 3D, qui peut rester tourné vers la caméra. |
| [Caméra](noeuds-scene.md#caméra-cameranode) | `CameraNode` | Une caméra animée. Elle n'agit que si **Affichage > Caméra de l'éditeur** est décoché. |
| [Essaim](noeuds-scene.md#essaim-swarmnode) | `SwarmNode` | Des milliers de copies d'un même objet, rangées en grille, en sphère, en tunnel ou en mot, qui bougent avec la musique. Voir [les essaims](../guide/essaims-formes.md#un-essaim). |
| [Forme sculptée](noeuds-scene.md#forme-sculptée-sculptnode) | `SculptNode` | Une forme calculée, qui n'existe dans aucun fichier : gouttes de métal, corail, fractale. Voir [des formes sculptées](../guide/essaims-formes.md#des-formes-sculptées). |
| [Formes à plat](noeuds-scene.md#formes-à-plat-graphicnode) | `GraphicNode` | Des formes nettes à plat : disques, anneaux, rayures, damiers, points, triangles, rayons, grilles. Deux formes se superposent, et leurs couleurs s'inversent là où elles se croisent. |
| [Grains](noeuds-scene.md#grains-gpuparticlenode) | `GpuParticleNode` | Jusqu'à 500 000 particules, calculées par la carte graphique : fumée, étincelles, galaxie, ou une forme ou un nuage de points qui se compose et se défait. Voir [les particules par centaines de milliers](../guide/essaims-formes.md#des-particules-par-centaines-de-milliers). |
| [Image plein écran](noeuds-scene.md#image-plein-écran-fullscreenoverlaynode) | `FullscreenOverlayNode` | Affiche une matière, une texture ou une vidéo sur tout l'écran, par-dessus la scène 3D. |
| [Images par face](noeuds-scene.md#images-par-face-facesnode) | `FacesNode` | Donne à chaque face d'un objet sa propre image : un cube, une façade, un décor de scène. Chaque partie du modèle est une face. |
| [Lumière](noeuds-scene.md#lumière-lightnode) | `LightNode` | Une lampe. Voir [les lumières](../guide/lumieres.md). |
| [Matière](noeuds-scene.md#matière-materialnode) | `MaterialNode` | Pose une matière existante sur un objet 3D. Si plusieurs textures ou matières sont reliées au même objet, la dernière reliée l'emporte. |
| [Monde sans fin](noeuds-scene.md#monde-sans-fin-worldnode) | `WorldNode` | Un décor sans fin qu'on traverse : arcades, escaliers, canyon fractal, grottes, ville qui s'enroule ou dunes. Le passage du milieu reste toujours libre. |
| [Objet 3D](noeuds-scene.md#objet-3d-sceneobjectnode) | `SceneObjectNode` | Un objet 3D dans la scène. C'est à lui que l'on relie les effets, les textures et les matières, par sa sortie `entity`. |
| [Particules](noeuds-scene.md#particules-particlenode) | `ParticleNode` | Un petit système de particules : fumée, feu, neige, étincelles… Pour de grandes quantités, prends un [GpuParticleNode](noeuds-scene.md#grains-gpuparticlenode). La couleur, l'opacité, le débit, la taille, la vitesse de départ et la durée de vie prennent celles du modèle quand leur entrée vaut -1 : voir [les particules](../guide/particules.md#les-régler-en-direct). |
| [Plan de caméra](noeuds-scene.md#plan-de-caméra-shotnode) | `ShotNode` | Un plan de caméra : une place, un mouvement et une durée calée sur la musique. Voir [les plans](../guide/cameras.md#les-plans). |
| [Pose d'une matière](noeuds-scene.md#pose-dune-matière-materialbridgenode) | `MaterialBridgeNode` | Relie un nœud qui produit une image (vidéo, mélange, bruit, spectrogramme…) à un objet 3D, un panneau ou un plein écran. |
| [Rampe de lampes](noeuds-scene.md#rampe-de-lampes-lightrignode) | `LightRigNode` | Une rampe de projecteurs, jusqu'à seize, qui balaient et s'allument tour à tour. Voir [une rampe de projecteurs](../guide/lumieres.md#une-rampe-de-projecteurs). |
| [Rubans](noeuds-scene.md#rubans-ribbonnode) | `RibbonNode` | Des rubans de lumière qui suivent un chemin, un objet ou des particules. Voir [des rubans](../guide/essaims-formes.md#des-rubans). |
| [Scène](noeuds-scene.md#scène-scenenode) | `SceneNode` | Une scène : un monde à part, avec ses objets, ses lumières et sa caméra. Voir [les scènes](../guide/scenes-partition.md#créer-une-scène). |
| [Set de textures](noeuds-scene.md#set-de-textures-texturesetnode) | `TextureSetNode` | Des couples « image grise + image couleur + facteur », faits pour nourrir un TextureBlendNode. Reproduit les « Fanions » de 2006. |
| [Structure](noeuds-scene.md#structure-trussnode) | `TrussNode` | Une structure de scène en tubes d'aluminium : pont, arche, cercle, mât, gril ou cadre. Les appareils de lumière s'y placent à la main. Un mât et une arche sont posés sur leur pied ; les autres formes sont centrées. |
| [Suite de textures](noeuds-scene.md#suite-de-textures-texturecyclenode) | `TextureCycleNode` | Une liste de textures qui défile, à la main, au tempo ou au son. |
| [Texte 3D](noeuds-scene.md#texte-3d-textnode) | `TextNode` | Un titre en lettres solides, que l'on éclaire et que l'on anime. Voir [un titre en relief](../guide/essaims-formes.md#un-titre-en-relief). |
| [Texture](noeuds-scene.md#texture-texturenode) | `TextureNode` | Pose une texture sur un objet 3D. Si plusieurs textures ou matières sont reliées au même objet, la dernière reliée l'emporte. |
| [Tunnel](noeuds-scene.md#tunnel-tunnelnode) | `TunnelNode` | Un tunnel sans fin autour de la vue. Il avance en battements, tourne, se divise, et ses parois portent une vidéo, une image ou un texte. |

## La lumière de scène

Catégorie **Lumière** du menu. [Voir la page](noeuds-lumiere.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Enregistrement DMX](noeuds-lumiere.md#enregistrement-dmx-dmxtapenode) | `DmxTapeNode` | Rejoue le show d'une console de lumière, enregistré avec le bouton Enregistrer du panneau Lumières. Il prend la place du réseau : les appareils et les entrées DMX l'entendent comme si la console était là. De lui-même, il n'envoie rien aux vrais appareils. |
| [Entrée DMX](noeuds-lumiere.md#entrée-dmx-dmxinputnode) | `DmxInputNode` | Reçoit des canaux DMX par le réseau, en Art-Net ou en sACN : une console de lumière ou un autre logiciel conduit alors n'importe quelle entrée de BBFx. |
| [Groupe d'appareils](noeuds-lumiere.md#groupe-dappareils-lightgroupnode) | `LightGroupNode` | Règle ensemble plusieurs nœuds d'appareils : une intensité, une couleur et un éclat communs. |
| [Image en lumière](noeuds-lumiere.md#image-en-lumière-picturelightsnode) | `PictureLightsNode` | Projette une image de BBFx sur les appareils reliés : chaque cellule prend la couleur de l'endroit où elle se trouve. Vidéo, texte, fluide, dessin, caméra : tout nœud qui produit une image convient. |
| [Motif de lumière](noeuds-lumiere.md#motif-de-lumière-lightpatternnode) | `LightPatternNode` | Un motif de lumière qui court sur les appareils reliés : course, vague, vumètre, gouttes, dessin animé… Il se calcule dans l'espace, cellule par cellule, en rythme. |
| [Sortie DMX](noeuds-lumiere.md#sortie-dmx-dmxoutputnode) | `DmxOutputNode` | Envoie des valeurs de BBFx sur des canaux DMX : machine à fumée, moteur, appareil sans modèle, lampe d'un autre genre. Le panneau Lumières dit où part chaque univers. Rien ne part sans ton accord, ni pendant un export. |

## Les déformations et les textures

Catégorie **Effets** du menu. [Voir la page](noeuds-effets.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Changement de teinte](noeuds-effets.md#changement-de-teinte-colorshiftnode) | `ColorShiftNode` | Change la couleur de toutes les matières d'un objet. Les couleurs d'origine reviennent quand on le débranche ou qu'on l'éteint. |
| [Déformation](noeuds-effets.md#déformation-deformnode) | `DeformNode` | Tord, coupe, fait fondre ou éclater l'objet relié, avec la musique. Voir [déformer un objet](../guide/essaims-formes.md#déformer-un-objet). |
| [Déformation Perlin](noeuds-effets.md#déformation-perlin-perlinfxnode) | `PerlinFxNode` | Déforme un objet 3D avec un bruit de Perlin : bosses, pointes, respiration. C'est l'effet signature de BBFx. |
| [Feedback](noeuds-effets.md#feedback-texturefeedbacknode) | `TextureFeedbackNode` | Garde l'image précédente et la redessine en la zoomant, la tournant ou la décalant : traînées et tunnels. |
| [Fluide](noeuds-effets.md#fluide-fluidnode) | `FluidNode` | Un vrai fluide, calculé par la carte graphique : encre sur du papier, fumée, peinture épaisse ou huile. La musique ouvre ses jets, un film le pousse, une image ou un mot y fond puis se reforme. |
| [Mélange de textures](noeuds-effets.md#mélange-de-textures-textureblendnode) | `TextureBlendNode` | Mélange deux textures A et B à travers un masque, avec défilement, rotation et taille pour chacune. C'est le « TextureFader » de 2006. Si une image manque, le nœud affiche `texture not found` avec son nom et garde l'image d'avant. |
| [Noir et blanc](noeuds-effets.md#noir-et-blanc-grayscalenode) | `GrayscaleNode` | Fabrique une copie en noir et blanc d'une image ou d'une vidéo. |
| [Shader](noeuds-effets.md#shader-shaderfxnode) | `ShaderFxNode` | Applique un shader livré ou écrit par toi à un objet 3D. Il passe par-dessus la matière et les images de l'objet. Chaque réglage décimal du shader devient une entrée du nœud. |
| [Spectrogramme](noeuds-effets.md#spectrogramme-spectrogramtexturenode) | `SpectrogramTextureNode` | Dessine le son en image : les fréquences dans une direction, le temps dans l'autre. Sans son relié, un signal d'essai s'affiche. Pour voir le morceau du projet, mets l'AudioCaptureNode sur `music`. |
| [Texture de bruit](noeuds-effets.md#texture-de-bruit-noisetexturenode) | `NoiseTextureNode` | Fabrique une texture de bruit, sans aucun fichier. |
| [Texture unie](noeuds-effets.md#texture-unie-textureblitternode) | `TextureBlitterNode` | Remplit une texture d'une couleur ou d'un motif simple. Aucun autre nœud ne peut la lire : elle ne sert qu'aux scripts Lua. |
| [Vague](noeuds-effets.md#vague-wavevertexshader) | `WaveVertexShader` | Fait onduler l'objet relié, comme un drapeau ou une nageoire. L'onde court le long de son axe X. Un même nœud peut en déformer plusieurs. |

## Les animations

Catégorie **Animation** du menu. [Voir la page](noeuds-animation.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Animation d'un personnage](noeuds-animation.md#animation-dun-personnage-animationstatenode) | `AnimationStateNode` | Joue une animation enregistrée dans un fichier 3D à squelette (`ninja.mesh`, `robot.mesh`, `fish.mesh`). |

## Les couleurs

Catégorie **Couleur** du menu. [Voir la page](noeuds-couleurs.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Palette](noeuds-couleurs.md#palette-palettenode) | `PaletteNode` | Trois couleurs accordées, tirées de quatre palettes. Voir [des couleurs qui vont ensemble](../guide/rendu.md#des-couleurs-qui-vont-ensemble). |

## Le lieu, le ciel et la brume

Catégorie **Environnement** du menu. [Voir la page](noeuds-environnement.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Brume](noeuds-environnement.md#brume-fognode) | `FogNode` | De l'air dans l'image : un brouillard qui cache les objets lointains, une brume au sol, des faisceaux visibles. Voir [la brume](../guide/rendu.md#la-brume). |
| [Ciel](noeuds-environnement.md#ciel-skyboxnode) | `SkyboxNode` | Le fond de la scène : une couleur, un dégradé ou un ciel complet. |
| [Lieu](noeuds-environnement.md#lieu-environmentnode) | `EnvironmentNode` | Un lieu autour de la scène : il l'éclaire, se reflète dans les matières et peut poser un sol. Voir [éclairer avec un lieu](../guide/rendu.md#éclairer-avec-un-lieu). |

## Les effets d'image

Catégorie **Effet d'image** du menu. [Voir la page](noeuds-image.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Effet d'image](noeuds-image.md#effet-dimage-compositornode) | `CompositorNode` | L'ancien nom du PostProcessNode, gardé pour les projets existants. Mêmes réglages et même résultat. |
| [Effet d'image (shader)](noeuds-image.md#effet-dimage-shader-postprocessnode) | `PostProcessNode` | Un effet appliqué à toute l'image : flou, kaléidoscope, vieille télé… Les entrées changent avec l'effet choisi : voir [les effets d'image](effets-image.md). |

## Le son

Catégorie **Son** du menu. [Voir la page](noeuds-audio.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Analyse du son](noeuds-audio.md#analyse-du-son-audioanalyzernode) | `AudioAnalyzerNode` | Mesure le son : niveau général et huit bandes de fréquences. Un AudioCaptureNode est ajouté d'office s'il n'y en a pas. |
| [Bandes de fréquences](noeuds-audio.md#bandes-de-fréquences-bandsplitnode) | `BandSplitNode` | Résume les huit bandes de l'analyseur en trois niveaux adoucis : graves, médiums, aigus. L'analyseur est ajouté et branché d'office. |
| [Détecteur de battements](noeuds-audio.md#détecteur-de-battements-beatdetectornode) | `BeatDetectorNode` | Repère les battements dans le son et mesure le tempo. Un analyseur et une capture sont ajoutés d'office. |
| [Entrée du son](noeuds-audio.md#entrée-du-son-audiocapturenode) | `AudioCaptureNode` | Écoute l'entrée son choisie dans le système, ou le morceau du projet, et la donne aux autres nœuds audio. |
| [Musique](noeuds-audio.md#musique-musicnode) | `MusicNode` | Le morceau du projet, en nombres : ses coups, ses niveaux, ses sections. Quand aucun morceau ne joue, les coups et les niveaux viennent du micro, s'il est ouvert. Voir [relier la musique au graphe](../guide/musique.md#relier-la-musique-au-graphe). |

## La vidéo

Catégorie **Vidéo** du menu. [Voir la page](noeuds-video.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Caméra en direct](noeuds-video.md#caméra-en-direct-livecameranode) | `LiveCameraNode` | L'image d'une caméra branchée au PC, une webcam par exemple. Elle ne s'allume qu'avec ton accord ; sans caméra, un film prend sa place. |
| [Découpe de vidéo](noeuds-video.md#découpe-de-vidéo-videoslicernode) | `VideoSlicerNode` | Ne joue qu'un morceau d'une vidéo, ou suit une position donnée par une manette ou un curseur (scratch). |
| [Fondu entre vidéos](noeuds-video.md#fondu-entre-vidéos-videocrossfadenode) | `VideoCrossfadeNode` | Passe en fondu d'une vidéo à une autre. Avec une seule vidéo reliée, elle sert des deux côtés. |
| [Silhouette](noeuds-video.md#silhouette-silhouettenode) | `SilhouetteNode` | Sépare une personne du décor dans l'image d'une caméra ou d'un film, et mesure ses gestes. Sans modèle d'intelligence artificielle. |
| [Vidéo](noeuds-video.md#vidéo-theoraclipnode) | `TheoraClipNode` | Lit une vidéo (.ogv ou .ogg) et en fait une matière. Voir [la vidéo](../guide/video.md). |
| [Vidéothèque](noeuds-video.md#vidéothèque-videolibrarynode) | `VideoLibraryNode` | Une liste de vidéos dont on change en direct. |

## Les entrées (MIDI, OSC, DMX, manettes)

Catégorie **Entrées** du menu. [Voir la page](noeuds-entrees.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Aiguillage de manette](noeuds-entrees.md#aiguillage-de-manette-joystickrouternode) | `JoystickRouterNode` | Combine un bouton et un axe de manette : l'axe ne passe que si le bouton le permet. |
| [Entrée Art-Net](noeuds-entrees.md#entrée-art-net-artnetinputnode) | `ArtnetInputNode` | Reçoit des canaux DMX envoyés par une console de lumière, par le réseau (Art-Net), à partir du canal 1. |
| [Entrée MIDI](noeuds-entrees.md#entrée-midi-midiinputnode) | `MidiInputNode` | Reçoit les notes, les boutons et le tempo d'un appareil MIDI. |
| [Entrée OSC](noeuds-entrees.md#entrée-osc-oscinputnode) | `OscInputNode` | Reçoit des messages OSC : tablette, TouchOSC, autre logiciel. Voir [les messages OSC](osc.md). |
| [Manette](noeuds-entrees.md#manette-gamepadnode) | `GamepadNode` | Toutes les commandes d'une manette, en sorties. Les boutons valent 0 ou 1, les sticks vont de -1 à 1, les gâchettes de 0 à 1. |

## Les envois (MIDI, OSC, DMX, partage d'image)

Catégorie **Sortie** du menu. [Voir la page](noeuds-envois.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Partage d'image](noeuds-envois.md#partage-dimage-textureshareoutputnode) | `TextureShareOutputNode` | Prévu pour partager l'image avec les autres logiciels du même ordinateur, comme le SpoutOutputNode. **Le partage d'image n'est pas inclus dans BBFx** : rien ne part. Éteint d'office. |
| [Sortie Art-Net](noeuds-envois.md#sortie-art-net-artnetoutputnode) | `ArtnetOutputNode` | Envoie des canaux DMX par le réseau, à partir du canal 1, au plus 40 fois par seconde. Rien ne part sans ton accord dans le panneau Lumières, ni pendant un export. |
| [Sortie MIDI](noeuds-envois.md#sortie-midi-midioutputnode) | `MidiOutputNode` | Envoie des notes, des contrôleurs ou une horloge à un appareil MIDI. Rien ne part pendant un export. |
| [Sortie NDI](noeuds-envois.md#sortie-ndi-ndioutputnode) | `NdiOutputNode` | Prévu pour envoyer l'image sur le réseau en NDI. **NDI n'est pas inclus dans BBFx** : rien ne part, et le nœud l'écrit dans l'Inspecteur. |
| [Sortie OSC](noeuds-envois.md#sortie-osc-oscoutputnode) | `OscOutputNode` | Envoie huit valeurs ensemble en OSC, dès que l'une d'elles change. Rien ne part pendant un export. |
| [Sortie Spout](noeuds-envois.md#sortie-spout-spoutoutputnode) | `SpoutOutputNode` | Prévu pour partager l'image avec les autres logiciels du même ordinateur, par Spout. **Le partage d'image n'est pas inclus dans BBFx** : rien ne part, et le nœud l'écrit dans l'Inspecteur dès que tu l'allumes. Éteint d'office. |
| [Vidéo vers LED (Art-Net)](noeuds-envois.md#vidéo-vers-led-art-net-artnetvideomappernode) | `ArtnetVideoMapperNode` | Envoie une image sur un mur ou un ruban de LED, par le réseau. Un univers porte jusqu'à 170 LED RGB, ou 128 LED RGBW. Rien ne part sans ton accord dans le panneau Lumières, ni pendant un export. |

## Les sorties (déformation et raccord)

Catégorie **Projection** du menu. [Voir la page](noeuds-sorties.md).

| Nœud | Nom technique | Rôle |
|---|---|---|
| [Bords fondus](noeuds-sorties.md#bords-fondus-blendnode) | `BlendNode` | Règle depuis le graphe les bords fondus d'une sortie, pour raccorder deux projecteurs. N'agit que si **Allumer les bords fondus** est coché pour cette sortie, dans la fenêtre Sorties. |
| [Warp](noeuds-sorties.md#warp-warpnode) | `WarpNode` | Déplace les quatre coins d'une sortie depuis le graphe, pour animer une déformation. 0 et 1 sont les bords de l'image. N'agit que si **Allumer le warp** est coché pour cette sortie, dans la fenêtre Sorties. |
