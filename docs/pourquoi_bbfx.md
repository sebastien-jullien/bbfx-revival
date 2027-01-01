# Pourquoi BBFx

*[English version below](#why-bbfx)*

**BBFx fabrique des spectacles d'images en trois dimensions, calculés en direct et calés sur la musique.** Rien n'est filmé d'avance : chaque image est dessinée au moment où vous la voyez. Vous pouvez donc tout changer pendant que la musique joue.

![Trois moments d'« Ignition »](pourquoi_images/ignition.jpg)

## Ce que ça donne

Au démarrage, une galerie propose onze spectacles. Un clic, et l'écran entier s'allume avec la musique.

| Spectacle | Ce qu'on y voit |
|---|---|
| **Ignition** | Dix mille colonnes d'acier jouent le spectre de la musique, puis forgent un nom |
| **Cathédrale** | Un buste de marbre tombe en poussière et devient un lion |
| **Néon 2084** | Une ville de nuit dont chaque tour est un écran |
| **X-Ray Day** | Le film de 2006, découpé et rayé à chaque coup de batterie |
| **Nuée** | Un demi-million de grains nagent comme un banc de poissons, prennent une forme, éclatent |
| **Organique** | Du métal liquide, une fractale qu'on traverse, de l'encre |
| **Régie** | Le spectacle que vous jouez : huit scènes sur les touches 1 à 8 |
| **Façade** | Un bâtiment entier sert d'écran |
| **Vertige** | Une chute dans un tunnel de films, des escaliers sans haut ni bas, un canyon |
| **Encre** | Une goutte d'encre devient un visage, des affiches, un nuage de points |
| **Lumière** | Une scène de concert dans le noir, que les projecteurs découvrent peu à peu |

Chacun s'ouvre comme n'importe quel projet. Vous pouvez regarder comment il est fait, le modifier et repartir de lui.

## À qui il sert

- **Vous mixez ou jouez en public.** Vous lancez des scènes à la mesure, au clavier, au contrôleur MIDI ou à la manette. BBFx suit votre musique, le micro ou l'horloge MIDI de votre table.
- **Vous faites de la musique.** Glissez un morceau sur la fenêtre : BBFx en trouve le tempo et les parties, puis propose un spectacle entier. Vous le retouchez, et vous exportez un MP4.
- **Vous projetez sur un décor ou une façade.** Jusqu'à huit sorties, chacune avec sa déformation et son fondu.
- **Vous éclairez une scène.** Vous préparez la lumière dans l'image, avec des projecteurs tirés d'une bibliothèque d'environ deux mille modèles. Le même spectacle peut ensuite commander les vrais.
- **Vous aimez fabriquer.** Tout se construit en reliant des blocs, sans programmer. Et si vous programmez, tout se commande aussi en Lua, pendant que la musique joue.

## Ce qu'il fait de différent

**La vraie 3D est au centre.** Beaucoup de logiciels de spectacle superposent des vidéos. Ici, une vidéo peut habiller un visage, une ville ou dix mille cubes, avec des lumières, des ombres et des reflets.

![Une même vidéo sur cinq supports](pourquoi_images/video.jpg)

**Tout tombe juste.** Une partition range les scènes, les caméras et les effets sur les mesures du morceau. L'export est calculé image par image : il ne saute jamais, même sur un ordinateur lent.

![La partition d'un spectacle](pourquoi_images/partition.jpg)

**La lumière de scène en fait partie.** Lyres, panneaux de LED, tubes et barres éclairent l'image, et leurs faisceaux se voient dans la brume. Ils suivent la musique comme le reste. Quand vous donnez votre accord, BBFx commande aussi les vrais projecteurs, par Art-Net ou sACN.

![La scène « Festival Night », le modèle « ELIDY Wall » et la scène « Backlit Diamonds »](pourquoi_images/stage_lighting.jpg)

Cette partie rend hommage à EREIMUL, fabricant de lumière à Rennes, et à ses panneaux ELIDY et PIXELIDY.

**Le montage reste visible.** Chaque valeur passe par un fil que vous voyez et que vous pouvez débrancher.

![Les blocs d'un spectacle, rangés et commentés](pourquoi_images/graphe.jpg)

**Il est livré plein.** Onze morceaux, cinquante scènes, quatre-vingt-trois effets, trente et une matières, des modèles, des boucles vidéo. Tout est réutilisable ; les licences sont dans [LICENSES.md](../resources/LICENSES.md). Le [catalogue](catalogue/index.html) montre tout en images.

**Il est libre et gratuit.** Licence MIT : pas d'abonnement, pas de filigrane, pas de limite de taille, et le code est ouvert.

## Ce qu'il ne fait pas

- Il ne remplace pas un logiciel de montage vidéo : on n'y coupe pas des rushes.
- Il ne lit que les vidéos Theora. Les MP4 et autres formats sont convertis à l'import, ce qui demande ffmpeg.
- BBFx est livré pour Windows et pour [Linux](documentation/demarrer/linux.md). Une carte graphique dédiée est conseillée ; les mesures sont dans le [journal des versions](../CHANGELOG.md).
- L'envoi vers les projecteurs a été contrôlé sur le réseau d'un ordinateur, pas encore sur du vrai matériel. Faites un essai au calme avant un spectacle.
- NDI et le partage d'image avec d'autres logiciels ne sont pas inclus.

## D'où il vient

BBFx est né en 2006 sous le nom de BonneBalleFX, pour jouer des images en concert. Le moteur a été réécrit, l'idée n'a pas changé : relier des blocs, bouger les mains, voir l'image répondre.

**Pour commencer :** lancez BBFx et ouvrez « Ignition ». Ensuite, suivez [Ton premier show](documentation/demarrer/premier-show.md).

---

# Why BBFx

**BBFx makes three-dimensional visual shows, computed live and locked to the music.** Nothing is filmed beforehand: every picture is drawn as you see it. So you can change anything while it plays.

![Three moments of "Ignition"](pourquoi_images/ignition.jpg)

## What it looks like

At startup, a gallery offers eleven shows. One click, and the whole screen lights up with the music.

| Show | What you see |
|---|---|
| **Ignition** | Ten thousand steel columns play the spectrum, then forge a name |
| **Cathédrale** | A marble bust crumbles to dust and becomes a lion |
| **Néon 2084** | A night city where every tower is a screen |
| **X-Ray Day** | The 2006 film, cut and scratched on every drum hit |
| **Nuée** | Half a million grains swim like a shoal, take a shape and burst |
| **Organique** | Liquid metal, a fractal you travel through, ink |
| **Régie** | The show you play: eight scenes on keys 1 to 8 |
| **Façade** | A whole building used as a screen |
| **Vertige** | A fall down a tunnel of films, stairs with no up and no down, a canyon |
| **Encre** | A drop of ink becomes a face, posters, a cloud of points |
| **Lumière** | A concert stage in the dark, uncovered little by little by its lamps |

Each one opens like any other project. You can look at how it is made, change it and start from it.

## Who it is for

- **You play live.** Launch scenes on the bar from the keyboard, a MIDI controller or a gamepad. BBFx follows your music, the microphone or the MIDI clock of your gear.
- **You make music.** Drop a track on the window: BBFx finds its tempo and its parts, then suggests a whole show. Adjust it, and export an MP4.
- **You project onto a set or a building.** Up to eight outputs, each with its own warp and blend.
- **You light a stage.** Prepare the lighting in the picture, with lamps from a library of about two thousand models. The same show can then drive the real ones.
- **You like building things.** Everything is made by connecting blocks, with no code. If you do write code, Lua controls everything too, while it plays.

## What makes it different

**Real 3D comes first.** Many show programs stack videos. Here a video can cover a face, a city or ten thousand cubes, with lights, shadows and reflections.

![One video on five surfaces](pourquoi_images/video.jpg)

**Everything lands on the beat.** A score places scenes, cameras and effects on the bars of the track. Export is computed frame by frame: it never skips, even on a slow computer.

![The score of a show](pourquoi_images/partition.jpg)

**Stage lighting is part of it.** Moving heads, LED panels, tubes and bars light the picture, and their beams show in the haze. They follow the music like everything else. Once you agree, BBFx also drives the real lamps, by Art-Net or sACN.

![The scene "Festival Night", the template "ELIDY Wall" and the scene "Backlit Diamonds"](pourquoi_images/stage_lighting.jpg)

This part is a tribute to EREIMUL, a lighting maker in Rennes, and to its ELIDY and PIXELIDY panels.

**You can see how it works.** Every value travels along a wire that you can see and unplug.

![The blocks of a show, sorted and commented](pourquoi_images/graphe.jpg)

**It comes full.** Eleven tracks, fifty scenes, eighty-three effects, thirty-one materials, models and video loops. All of it can be reused; the licenses are in [LICENSES.md](../resources/LICENSES.md). The [catalogue](catalogue/index.html) shows everything in pictures.

**It is free and open.** MIT License: no subscription, no watermark, no size limit, and the code is public.

## What it does not do

- It does not replace a video editor: you do not cut rushes with it.
- It only plays Theora videos. MP4 and other formats are converted on import, which needs ffmpeg.
- BBFx is delivered for Windows and for Linux. A dedicated graphics card is recommended; measurements are in the [changelog](../CHANGELOG.md).
- What it sends to the lamps was checked on the network of one computer, not yet on a real lamp. Try it calmly before a show.
- NDI and picture sharing with other programs are not included.

## Where it comes from

BBFx was born in 2006 as BonneBalleFX, to play pictures at concerts. The engine has been rewritten, the idea has not changed: connect blocks, move your hands, watch the picture answer.

**To begin:** start BBFx and open "Ignition". Then follow [Ton premier show](documentation/demarrer/premier-show.md) (in French).
