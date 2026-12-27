# Les presets d'avant

Le groupe **Classics** du panneau **Presets** garde les **100 presets** d'avant la 3.6.0, dont 5 sont l'autre nom d'un preset existant. Les effets récents sont dans [la galerie](galerie.md).

Pour savoir t'en servir : [les presets et les modèles](../guide/presets-modeles.md#les-presets-davant).

Les images montrent le preset posé dans une scène vide. Quand un preset a besoin d'un objet (caméra, couleur, effet d'image), il est montré sur une tête d'ogre éclairée.

Dans cette page : [Caméras](#caméras), [Couleurs](#couleurs), [Scènes composées](#scènes-composées), [Déformations](#déformations), [Particules](#particules), [Effets d'image](#effets-dimage), [Shaders](#shaders), [Concert (VJ)](#concert-vj).

## Caméras

Catégorie **Camera** du panneau Presets : 5 presets.

Pour voir leur mouvement, décoche **View > Use Editor Camera** : voir [qui tient la caméra](../guide/cameras.md#qui-tient-la-caméra).

| Image | Preset | Description | Nœuds créés |
|---|---|---|---|
| ![auto_track](../images/presets/auto_track.webp) | `auto_track` | Caméra qui suit le premier objet visible de la scène, à 200 unités de lui. *Demande une scène avec au moins un objet.* | [CameraNode](noeuds-scene.md#cameranode) |
| ![dolly_zoom](../images/presets/dolly_zoom.webp) | `dolly_zoom` | Caméra qui avance et recule pendant que son angle s'ouvre et se ferme : l'objet garde sa taille, le décor bouge derrière lui. *Demande une scène avec au moins un objet.* | [CameraNode](noeuds-scene.md#cameranode) |
| ![fly_through](../images/presets/fly_through.webp) | `fly_through` | Caméra qui part du centre vers les Z positifs, fait demi-tour à 100 unités et retraverse la scène. Place tes objets entre 30 et 100 sur l'axe Z pour les voir arriver. *Demande une scène avec au moins un objet.* | [CameraNode](noeuds-scene.md#cameranode) |
| ![orbit_slow](../images/presets/orbit_slow.webp) | `orbit_slow` | Caméra qui tourne lentement autour du sujet. *Demande une scène avec au moins un objet.* | [CameraNode](noeuds-scene.md#cameranode) |
| ![shake_beat](../images/presets/shake_beat.webp) | `shake_beat` | Caméra en orbite, secouée à chaque battement. *Demande une scène avec au moins un objet.* | [BeatTriggerNode](noeuds-signal.md#beattriggernode), [CameraNode](noeuds-scene.md#cameranode), [MapperNode](noeuds-calcul.md#mappernode) |

## Couleurs

Catégorie **Color** du panneau Presets : 7 presets.

| Image | Preset | Description | Nœuds créés |
|---|---|---|---|
| ![color_shift](../images/presets/color_shift.webp) | `color_shift` | Autre nom de `hue_cycle`. *Choisis d'abord l'objet à teinter.* | [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LFONode](noeuds-signal.md#lfonode) |
| ![desaturate](../images/presets/desaturate.webp) | `desaturate` | Passe toute l'image en noir et blanc. `lut_intensity` dose l'effet, de 0 à 1. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![flash_strobe](../images/presets/flash_strobe.webp) | `flash_strobe` | Éclair blanc à chaque battement, donné par une lampe placée devant la scène. *Demande une scène avec au moins un objet.* | [BeatTriggerNode](noeuds-signal.md#beattriggernode), [LightNode](noeuds-scene.md#lightnode), [MapperNode](noeuds-calcul.md#mappernode) |
| ![gradient_pulse](../images/presets/gradient_pulse.webp) | `gradient_pulse` | Boule couverte d'un plasma arc-en-ciel qui défile vite. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![hue_cycle](../images/presets/hue_cycle.webp) | `hue_cycle` | Fait passer l'objet par toutes les couleurs, un tour en dix secondes. La vitesse est la `frequency` du LFONode. *Choisis d'abord l'objet à teinter.* | [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LFONode](noeuds-signal.md#lfonode) |
| ![material_cycle](../images/presets/material_cycle.webp) | `material_cycle` | Comme `hue_cycle`, en plus rapide et en plus soutenu : quatre tours en dix secondes. *Choisis d'abord l'objet à teinter.* | [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LFONode](noeuds-signal.md#lfonode) |
| ![monochrome_fade](../images/presets/monochrome_fade.webp) | `monochrome_fade` | Toute l'image passe lentement au noir et blanc, puis revient en couleurs. *Demande une scène avec au moins un objet.* | [LFONode](noeuds-signal.md#lfonode), [PostProcessNode](noeuds-image.md#postprocessnode) |

## Scènes composées

Catégorie **Composition** du panneau Presets : 20 presets.

La plupart apportent leur propre caméra. Pour voir par elle, décoche **View > Use Editor Camera**.

| Image | Preset | Description | Nœuds créés |
|---|---|---|---|
| ![barrel_roll](../images/presets/barrel_roll.webp) | `barrel_roll` | Tonneau bosselé par un bruit de Perlin, avec une lampe et une caméra en orbite. La lampe naît dans le tonneau : pour l'éclairer comme sur l'image, mets la `position.y` de la lampe à 60 et sa `position.z` à 120. | [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![bonneballe_classic](../images/presets/bonneballe_classic.webp) | `bonneballe_classic` | La scène emblème : boule Perlin turquoise, effet Bloom et caméra en orbite. | [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [PostProcessNode](noeuds-image.md#postprocessnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![cube_transform](../images/presets/cube_transform.webp) | `cube_transform` | Cube turquoise qui se déforme à chaque battement, puis reprend sa forme. | [BeatTriggerNode](noeuds-signal.md#beattriggernode), [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [MapperNode](noeuds-calcul.md#mappernode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![fish_swim](../images/presets/fish_swim.webp) | `fish_swim` | Poisson dont le corps ondule, avec une caméra en orbite. | [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![fluid_dreams](../images/presets/fluid_dreams.webp) | `fluid_dreams` | Boule couverte de nuages colorés qui coulent, avec une caméra en orbite. Des points de poussière lumineuse sortent de la boule et flottent autour d'elle. | [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [ParticleNode](noeuds-scene.md#particlenode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![fractal_explorer](../images/presets/fractal_explorer.webp) | `fractal_explorer` | Fractale de Mandelbrot sur un écran, avec un zoom qui va et vient. | [LFONode](noeuds-signal.md#lfonode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![frequency_landscape](../images/presets/frequency_landscape.webp) | `frequency_landscape` | Collines qui montent avec les graves, les médiums et les aigus du micro. Demande une entrée son. | [AudioAnalyzerNode](noeuds-audio.md#audioanalyzernode), [AudioCaptureNode](noeuds-audio.md#audiocapturenode), [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [MapperNode](noeuds-calcul.md#mappernode) ×3, [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![glitch_art](../images/presets/glitch_art.webp) | `glitch_art` | Boule Perlin vue à travers deux effets d'image : ChromaticAberration et VHS. | [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [PostProcessNode](noeuds-image.md#postprocessnode) ×2, [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![glitch_corruption](../images/presets/glitch_corruption.webp) | `glitch_corruption` | Boule vue à travers deux effets d'image : FeedbackZoom et VHS. | [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [PostProcessNode](noeuds-image.md#postprocessnode) ×2, [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![knot_dance](../images/presets/knot_dance.webp) | `knot_dance` | Nœud bleu et bosselé, avec une caméra en orbite. | [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![landscape_deform](../images/presets/landscape_deform.webp) | `landscape_deform` | Collines qui se soulèvent avec le tempo et changent lentement de couleur. | [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LFONode](noeuds-signal.md#lfonode), [LightNode](noeuds-scene.md#lightnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![neon_geometry](../images/presets/neon_geometry.webp) | `neon_geometry` | Un tore déformé et un nœud, peints en magenta vif, avec une caméra en orbite. | [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) ×2 |
| ![particle_symphony](../images/presets/particle_symphony.webp) | `particle_symphony` | Feu, arcs électriques, étincelles et poussière ensemble. | [ParticleNode](noeuds-scene.md#particlenode) ×4 |
| ![perlin_sphere](../images/presets/perlin_sphere.webp) | `perlin_sphere` | La BonneBalle : boule déformée par un bruit de Perlin. | [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![retro_arcade](../images/presets/retro_arcade.webp) | `retro_arcade` | Boule rouge vue à travers deux effets d'image, Posterize et ASCII : peu de couleurs, écrites avec des caractères, comme sur un vieux terminal. | [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [PostProcessNode](noeuds-image.md#postprocessnode) ×2, [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![starwars_tribute](../images/presets/starwars_tribute.webp) | `starwars_tribute` | Étoiles, galaxie et étincelles ensemble, avec une caméra en orbite : un hommage au tableau de 2006. | [CameraNode](noeuds-scene.md#cameranode), [ParticleNode](noeuds-scene.md#particlenode) ×3 |
| ![texture_vjing](../images/presets/texture_vjing.webp) | `texture_vjing` | Boule qui change de texture à chaque battement. | [LightNode](noeuds-scene.md#lightnode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [TextureCycleNode](noeuds-scene.md#texturecyclenode) |
| ![tunnel_infinite](../images/presets/tunnel_infinite.webp) | `tunnel_infinite` | Rayures arc-en-ciel qui sortent d'un point et s'élargissent, sur une boule, comme si tu avançais dans un tunnel. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![tunnel_party](../images/presets/tunnel_party.webp) | `tunnel_party` | Tunnel de particules qui file et s'embrase à chaque battement. | [BeatTriggerNode](noeuds-signal.md#beattriggernode), [CameraNode](noeuds-scene.md#cameranode), [MapperNode](noeuds-calcul.md#mappernode) ×2, [ParticleNode](noeuds-scene.md#particlenode) |
| ![waveform_ring](../images/presets/waveform_ring.webp) | `waveform_ring` | Anneau qui gonfle à chaque battement. Pour qu'il suive le son, ajoute un BandSplitNode et relie ses sorties `low`, `mid` et `high` aux entrées `bass`, `mid` et `high` du shader. | [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [LightNode](noeuds-scene.md#lightnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |

## Déformations

Catégorie **Geometry** du panneau Presets : 9 presets.

Sauf `elastic_bounce`, ils n'apportent pas de lampe : dans une scène vide, l'objet reste sombre. Ajoute un [LightNode](noeuds-scene.md#lightnode), puis mets sa `position.y` à 60 et sa `position.z` à 120.

| Image | Preset | Description | Nœuds créés |
|---|---|---|---|
| ![elastic_bounce](../images/presets/elastic_bounce.webp) | `elastic_bounce` | Tête d'ogre dont la surface se hérisse à chaque battement, puis se calme. | [BeatTriggerNode](noeuds-signal.md#beattriggernode), [LightNode](noeuds-scene.md#lightnode), [MapperNode](noeuds-calcul.md#mappernode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![geosphere_explode](../images/presets/geosphere_explode.webp) | `geosphere_explode` | Autre nom de `perlin_explosion`. | [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![perlin_breath](../images/presets/perlin_breath.webp) | `perlin_breath` | Autre nom de `perlin_organic`. | [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![perlin_explosion](../images/presets/perlin_explosion.webp) | `perlin_explosion` | Boule hérissée de grandes pointes. Pour les accélérer, baisse `timeDensity`. | [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![perlin_glitch](../images/presets/perlin_glitch.webp) | `perlin_glitch` | Boule hérissée de pointes moyennes. Pour un bruit nerveux, baisse `timeDensity` vers 0,5. | [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![perlin_organic](../images/presets/perlin_organic.webp) | `perlin_organic` | Boule hérissée de petites pointes qui frémissent vite. Pour la calmer, monte `timeDensity`. | [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![perlin_pulse](../images/presets/perlin_pulse.webp) | `perlin_pulse` | Autre nom de `perlin_explosion`. | [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![vertex_noise](../images/presets/vertex_noise.webp) | `vertex_noise` | Autre nom de `perlin_glitch`. | [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode) |
| ![wave_morph](../images/presets/wave_morph.webp) | `wave_morph` | Tête d'ogre parcourue par une onde. Ajoute un LightNode : sans lampe, la tête reste presque noire. L'image en a deux. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [WaveVertexShader](noeuds-effets.md#wavevertexshader) |

## Particules

Catégorie **Particle** du panneau Presets : 18 presets.

| Image | Preset | Description | Nœuds créés |
|---|---|---|---|
| ![aureola](../images/presets/aureola.webp) | `aureola` | Grands halos pâles couchés à plat, qui envahissent la vue. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![bubbles](../images/presets/bubbles.webp) | `bubbles` | Bulles lumineuses, si serrées qu'elles forment une masse blanche et bleue. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![confetti](../images/presets/confetti.webp) | `confetti` | Nuage serré de confettis roses, blancs et violets. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![electric_arc](../images/presets/electric_arc.webp) | `electric_arc` | Filets bleutés très rapides, qui jaillissent vers le haut. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![fire](../images/presets/fire.webp) | `fire` | Grande lueur jaune et orange qui remplit la vue. Recule avec la molette. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![fireflies](../images/presets/fireflies.webp) | `fireflies` | Nuée de lucioles vertes et jaunes. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![galaxy](../images/presets/galaxy.webp) | `galaxy` | Amas de particules très lumineux, blanc au centre. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![jet_exhaust](../images/presets/jet_exhaust.webp) | `jet_exhaust` | Flamme de réacteur jaune, d'après les exemples d'OGRE. `velocity` règle sa vitesse. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![laser_beam](../images/presets/laser_beam.webp) | `laser_beam` | Jet vert, étroit et discret. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![magic_dust](../images/presets/magic_dust.webp) | `magic_dust` | Nuage de poussière blanche et lumineuse. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![matrix_rain](../images/presets/matrix_rain.webp) | `matrix_rain` | Pluie de particules vertes, si dense qu'elle forme une nappe. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![neon_trail](../images/presets/neon_trail.webp) | `neon_trail` | Traits verts lumineux qui montent. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![particle_tunnel](../images/presets/particle_tunnel.webp) | `particle_tunnel` | Amas lumineux blanc bordé de violet, repris du tunnel de 2006. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![rain_drops](../images/presets/rain_drops.webp) | `rain_drops` | Gouttes vertes et translucides qui tombent. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![smoke_rise](../images/presets/smoke_rise.webp) | `smoke_rise` | Fumée épaisse qui monte et remplit la vue. Recule avec la molette. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![snowfall](../images/presets/snowfall.webp) | `snowfall` | Flocons blancs qui tombent. | [ParticleNode](noeuds-scene.md#particlenode) |
| ![spark_burst](../images/presets/spark_burst.webp) | `spark_burst` | Gerbe d'étincelles à chaque battement. | [BeatTriggerNode](noeuds-signal.md#beattriggernode), [MapperNode](noeuds-calcul.md#mappernode), [ParticleNode](noeuds-scene.md#particlenode) |
| ![star_field](../images/presets/star_field.webp) | `star_field` | Champ d'étoiles qui entoure la vue. | [ParticleNode](noeuds-scene.md#particlenode) |

## Effets d'image

Catégorie **PostProcess** du panneau Presets : 14 presets.

| Image | Preset | Description | Nœuds créés |
|---|---|---|---|
| ![bloom_dream](../images/presets/bloom_dream.webp) | `bloom_dream` | Effet Bloom : les parties claires débordent un peu. Discret sur une scène sombre. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![bw_high_contrast](../images/presets/bw_high_contrast.webp) | `bw_high_contrast` | Image en noir et blanc contrasté. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![color_grade_cinematic](../images/presets/color_grade_cinematic.webp) | `color_grade_cinematic` | Couleurs chaudes et contraste renforcé, comme au cinéma. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![color_lut_cinematic](../images/presets/color_lut_cinematic.webp) | `color_lut_cinematic` | Couleurs de cinéma, froides et contrastées. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![depth_of_field](../images/presets/depth_of_field.webp) | `depth_of_field` | Net à une distance, flou devant et derrière, comme avec un appareil photo. `focus` choisit la distance. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![feedback_tunnel](../images/presets/feedback_tunnel.webp) | `feedback_tunnel` | Tunnel fait de l'image précédente, zoomée et tournée. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![halftone_comic](../images/presets/halftone_comic.webp) | `halftone_comic` | Trame de points, façon bande dessinée. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![heat_distort](../images/presets/heat_distort.webp) | `heat_distort` | Boule sombre parcourue de lignes bleues qui coulent. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![mirror_kaleidoscope](../images/presets/mirror_kaleidoscope.webp) | `mirror_kaleidoscope` | Kaléidoscope sur toute l'image. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![oil_painting](../images/presets/oil_painting.webp) | `oil_painting` | Image peinte à l'huile. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![old_film](../images/presets/old_film.webp) | `old_film` | Image tordue et tachée, comme sur une vieille télévision. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![radial_zoom](../images/presets/radial_zoom.webp) | `radial_zoom` | Flou qui part du centre et grandit vers les bords. Discret quand le sujet est au centre. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![sketch_mode](../images/presets/sketch_mode.webp) | `sketch_mode` | Dessin en noir et blanc, fait de hachures croisées. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |
| ![split_tone_warm](../images/presets/split_tone_warm.webp) | `split_tone_warm` | Couleurs chaudes et dorées. *Demande une scène avec au moins un objet.* | [PostProcessNode](noeuds-image.md#postprocessnode) |

## Shaders

Catégorie **Shader** du panneau Presets : 20 presets.

Quatre d'entre eux transforment l'image de l'objet : `datamosh`, `glitch_fx`, `motion_trail` et `pixel_sort`. Change **Material**, dans l'Inspector de l'objet, pour qu'ils travaillent sur une autre image.

| Image | Preset | Description | Nœuds créés |
|---|---|---|---|
| ![audio_pulse_deform](../images/presets/audio_pulse_deform.webp) | `audio_pulse_deform` | Boule couverte d'un plasma coloré, qui gonfle à chaque battement. Pour qu'elle suive le son, ajoute un BandSplitNode et relie ses sorties `low`, `mid` et `high` aux entrées `bass`, `mid` et `high` du shader. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![cellular_life](../images/presets/cellular_life.webp) | `cellular_life` | Boule couverte de cases vertes et noires qui s'allument et s'éteignent, proche du jeu de la vie. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![datamosh](../images/presets/datamosh.webp) | `datamosh` | Boule de roche grise dont l'image saute par blocs, façon vidéo abîmée. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![explode_mesh](../images/presets/explode_mesh.webp) | `explode_mesh` | Boule couverte d'un plasma, dont la surface éclate en pointes qui bougent sans cesse. `intensity` règle leur longueur. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![fbm_clouds](../images/presets/fbm_clouds.webp) | `fbm_clouds` | Boule couverte de nuages colorés qui coulent. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![flatten_squash](../images/presets/flatten_squash.webp) | `flatten_squash` | Boule couverte d'un plasma, aplatie en disque. `flatness` va de 0, la forme d'origine, à 1, tout plat. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![fluid_fire](../images/presets/fluid_fire.webp) | `fluid_fire` | Boule couverte de flammes dessinées par un shader. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![glitch_fx](../images/presets/glitch_fx.webp) | `glitch_fx` | Boule en tôle rouillée dont des blocs se décalent par à-coups. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![hexagonal_grid](../images/presets/hexagonal_grid.webp) | `hexagonal_grid` | Boule pavée d'hexagones colorés. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![inflate_breath](../images/presets/inflate_breath.webp) | `inflate_breath` | Boule couverte d'un plasma, qui respire : elle gonfle, puis rapetisse. | [LFONode](noeuds-signal.md#lfonode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![julia_explorer](../images/presets/julia_explorer.webp) | `julia_explorer` | Fractale de Julia qui se transforme, sur une boule. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![mandelbrot_explorer](../images/presets/mandelbrot_explorer.webp) | `mandelbrot_explorer` | Fractale de Mandelbrot, zoom et couleurs animés, sur une boule. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![moire_pattern](../images/presets/moire_pattern.webp) | `moire_pattern` | Motif de moiré coloré qui défile, sur une boule. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![motion_trail](../images/presets/motion_trail.webp) | `motion_trail` | Boule en acier rouillé, floue comme si elle bougeait. La direction du flou tourne lentement. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![perlin_gpu_deform](../images/presets/perlin_gpu_deform.webp) | `perlin_gpu_deform` | Boule couverte d'un plasma, dont la surface se creuse et se gonfle sans cesse. Le calcul est fait par la carte graphique. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![pixel_sort](../images/presets/pixel_sort.webp) | `pixel_sort` | Boule en pierres dont les parties claires ondulent par bandes. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![spiral_twist](../images/presets/spiral_twist.webp) | `spiral_twist` | Boule vrillée autour de son axe vertical, au point d'éclater en lamelles. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![texture_sweep](../images/presets/texture_sweep.webp) | `texture_sweep` | Forme calculée par lancer de rayons, posée sur une boule, qui se transforme. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![wave_gpu_morph](../images/presets/wave_gpu_morph.webp) | `wave_gpu_morph` | Boule couverte d'un plasma, traversée par des vagues. Le calcul est fait par la carte graphique. | [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |
| ![waveform_display](../images/presets/waveform_display.webp) | `waveform_display` | Courbe verte lumineuse, façon oscilloscope, sur une boule. Sa hauteur suit le son du micro. | [AudioAnalyzerNode](noeuds-audio.md#audioanalyzernode), [AudioCaptureNode](noeuds-audio.md#audiocapturenode), [MapperNode](noeuds-calcul.md#mappernode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [ShaderFxNode](noeuds-effets.md#shaderfxnode) |

## Concert (VJ)

Catégorie **VJ** du panneau Presets : 7 presets.

| Image | Preset | Description | Nœuds créés |
|---|---|---|---|
| ![fanions_dans_la_plaine](../images/presets/fanions_dans_la_plaine.webp) | `fanions_dans_la_plaine` | Reproduction du set de 2006 : deux suites de textures mêlées par un masque. Manette : le bouton A passe à la suite, le bouton B tenu laisse le stick gauche faire glisser les textures. | [CameraNode](noeuds-scene.md#cameranode), [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode), [GamepadNode](noeuds-entrees.md#gamepadnode), [JoystickRouterNode](noeuds-entrees.md#joystickrouternode) ×3, [LightNode](noeuds-scene.md#lightnode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode), [TextureBlendNode](noeuds-effets.md#textureblendnode), [TextureCycleNode](noeuds-scene.md#texturecyclenode) ×2 |
| ![feedback_organic](../images/presets/feedback_organic.webp) | `feedback_organic` | Bruit nuageux en plein écran, mêlé à l'image précédente. Il ne bouge pas tant que tu n'animes rien. | [CameraNode](noeuds-scene.md#cameranode), [ColorShiftNode](noeuds-effets.md#colorshiftnode), [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode), [LightNode](noeuds-scene.md#lightnode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode), [NoiseTextureNode](noeuds-effets.md#noisetexturenode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [TextureFeedbackNode](noeuds-effets.md#texturefeedbacknode) |
| ![multibank_chamber](../images/presets/multibank_chamber.webp) | `multibank_chamber` | Deux textures mélangées en plein écran. Le bouton A de la manette passe au couple suivant. | [CameraNode](noeuds-scene.md#cameranode), [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode), [GamepadNode](noeuds-entrees.md#gamepadnode), [JoystickRouterNode](noeuds-entrees.md#joystickrouternode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode), [MultiTextureBankNode](noeuds-scene.md#multitexturebanknode), [TextureBlendNode](noeuds-effets.md#textureblendnode) |
| ![spectrogram_displacement](../images/presets/spectrogram_displacement.webp) | `spectrogram_displacement` | Le son du micro, dessiné en spectrogramme, habille une boule qui gonfle avec lui. Demande une entrée son. | [AudioAnalyzerNode](noeuds-audio.md#audioanalyzernode), [AudioCaptureNode](noeuds-audio.md#audiocapturenode), [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [MapperNode](noeuds-calcul.md#mappernode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode), [PerlinFxNode](noeuds-effets.md#perlinfxnode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [SpectrogramTextureNode](noeuds-effets.md#spectrogramtexturenode) |
| ![theora_on_geosphere](../images/presets/theora_on_geosphere.webp) | `theora_on_geosphere` | Vidéo posée sur une boule 3D. | [CameraNode](noeuds-scene.md#cameranode), [LightNode](noeuds-scene.md#lightnode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [TheoraClipNode](noeuds-video.md#theoraclipnode) |
| ![video_scrub_loop](../images/presets/video_scrub_loop.webp) | `video_scrub_loop` | Vidéo qui va et vient. Avec une manette : bouton A tenu, le stick gauche la pousse plus loin. | [CameraNode](noeuds-scene.md#cameranode), [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode), [GamepadNode](noeuds-entrees.md#gamepadnode), [JoystickRouterNode](noeuds-entrees.md#joystickrouternode), [LFONode](noeuds-signal.md#lfonode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode), [MathNode](noeuds-calcul.md#mathnode), [TheoraClipNode](noeuds-video.md#theoraclipnode), [VideoSlicerNode](noeuds-video.md#videoslicernode) |
| ![vj_complete_show](../images/presets/vj_complete_show.webp) | `vj_complete_show` | Scène complète à la manette : deux vidéos en fondu, jeux de textures et spectrogramme. Au repos, une vidéo remplit l'écran. | [AudioCaptureNode](noeuds-audio.md#audiocapturenode), [CameraNode](noeuds-scene.md#cameranode), [FullscreenOverlayNode](noeuds-scene.md#fullscreenoverlaynode) ×2, [GamepadNode](noeuds-entrees.md#gamepadnode), [JoystickRouterNode](noeuds-entrees.md#joystickrouternode) ×2, [LightNode](noeuds-scene.md#lightnode), [MaterialBridgeNode](noeuds-scene.md#materialbridgenode) ×2, [MultiTextureBankNode](noeuds-scene.md#multitexturebanknode), [SceneObjectNode](noeuds-scene.md#sceneobjectnode), [SpectrogramTextureNode](noeuds-effets.md#spectrogramtexturenode), [TextureBlendNode](noeuds-effets.md#textureblendnode), [TextureFeedbackNode](noeuds-effets.md#texturefeedbacknode), [TheoraClipNode](noeuds-video.md#theoraclipnode) ×2, [VideoCrossfadeNode](noeuds-video.md#videocrossfadenode) |
