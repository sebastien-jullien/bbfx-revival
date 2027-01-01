# La musique

BBFx joue ton morceau, trouve son tempo et cale tout le show dessus. La carte son donne l'heure : l'image et la musique restent ensemble, du début à la fin.

## Choisir un morceau

Dépose un fichier WAV, FLAC, MP3 ou OGG sur la fenêtre de BBFx. Ou ouvre **Connecter > Musique** et clique sur **Choisir un morceau...**.

BBFx écoute le morceau en entier et en tire quatre choses : le tempo, le premier temps, la batterie et les parties. **Espace** lance la lecture et la met en pause.

| Réglage | Effet |
|---|---|
| **Volume** | Volume du morceau seul. |
| **Délai (ms)** | Au-dessus de 0, l'image attend le son : pour une grande salle. En dessous, elle passe devant : pour un projecteur lent. Le retard de ta carte son est déjà compté. |
| **Changer de morceau...** | Remplace le morceau. |
| **Retirer** | L'enlève du projet. |

![Le panneau Musique.](../images/p_music.webp)
*Le panneau Musique.*

## Corriger le tempo

Sous **Grille**, quatre lampes battent avec la grille. La première, orange, marque le début de chaque mesure. Si elles ne battent pas avec le morceau :

| Ce que tu vois | Ce que tu fais |
|---|---|
| Elles battent deux fois trop lentement, ou trop vite | **x2** ou **/2**. |
| Le tempo est faux | Lance la lecture et tape la mesure sur **Tap**, en partant du premier temps d'une mesure. La grille suit à partir du quatrième coup. Ou écris le tempo dans **BPM**. |
| La lampe orange tombe sur le mauvais temps | **-1 battement** ou **+1 battement**. |
| Elles sont un peu en avance ou en retard | **+10 ms** ou **-10 ms**. |
| Le morceau commence par un passage sans rythme | Mets la lecture sur le vrai premier temps, puis clique sur **La première mesure commence ici**. |

Chaque correction s'annule avec **Ctrl+Z**.

## Les parties du morceau

**Parties du morceau** montre les parties trouvées, avec leur énergie. BBFx leur donne un nom : **Intro**, **Couplet**, **Montée**, **Drop**, **Break**, **Outro**.

**En faire les sections du show** en fait les sections de la [partition](scenes-partition.md). Attention : elles remplacent celles que tu avais écrites. **Ctrl+Z** les ramène.

## Relier la musique au graphe

Crée un nœud **Musique**. Ses sorties suivent le morceau :

| Sortie | Ce qu'elle donne |
|---|---|
| **Kick**, **Snare**, **Charley** | Un coup à chaque grosse caisse, caisse claire ou charleston, qui retombe ensuite. **Retombée du kick**, **Retombée du snare** et **Retombée du charley** règlent la durée de cette retombée, en secondes. |
| **Graves**, **Médiums**, **Aigus** | Le niveau des graves, des médiums et des aigus, de 0 à 1. |
| **Énergie** | À quel point le morceau est plein à cet instant, de 0 à 1. |
| **Section**, **Avancée de la section** | Le numéro de la section en cours, et où elle en est, de 0 à 1. |
| **En lecture**, **Position** | 1 quand le morceau s'entend, et la position en secondes. |

Pour faire grossir un objet à chaque grosse caisse, relie **Kick** à un nœud **Conversion de plage**, puis à **Taille X**, **Taille Y** et **Taille Z**.

Beaucoup de nœuds n'ont même pas besoin de ce lien. Les [essaims, les textes, les rubans et les formes](essaims-formes.md) ont une entrée **Son** : à 1, ils suivent la musique d'eux-mêmes.

## Jouer avec un micro

Pour un DJ ou un groupe, coche **Écouter le micro** dans le panneau **Musique**. Tout ce qui bouge en musique suit alors ce que le micro entend, nœud **Musique** compris. Un morceau qui joue passe toujours avant le micro.

BBFx prend l'entrée son par défaut du système. Pour un travail plus fin, fréquence par fréquence, voir [Écouter une entrée son](son-tempo.md).
