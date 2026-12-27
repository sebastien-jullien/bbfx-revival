# Le DMX et l'Art-Net

L'Art-Net transporte le DMX, le langage des projecteurs de scène, par le réseau. Il faut un boîtier Art-Net entre le réseau et tes projecteurs.

## Commander un projecteur

1. Crée un `ArtnetOutputNode`.
2. Règle **Destination IP** (l'adresse du boîtier), **Universe** et **Channel Count** : le numéro du dernier canal à envoyer. Pour un projecteur de trois canaux à l'adresse 10, écris 12, et sers-toi de `ch10` à `ch12`.
3. Relie des valeurs à `ch1`, `ch2`, `ch3`… De 0 à 1, elles deviennent 0 à 255.

Exemple : pour un projecteur rouge, vert, bleu à l'adresse 1, `ch1` est le rouge, `ch2` le vert et `ch3` le bleu. Relie l'`envelope` d'un `BeatTriggerNode` à `ch1` : il bat en rouge.

L'envoi se fait au plus 44 fois par seconde.

Pour tout éteindre, **PANIC ALL** (Ctrl+Shift+1) met à zéro les canaux sans lien ni piste. Un canal relié, ou animé par la timeline, reprend aussitôt sa valeur : retire d'abord son lien, ou rends sa piste muette. Éteindre ou supprimer le nœud met aussi ses canaux à zéro : les projecteurs s'éteignent. Rallumé, il rend ses valeurs.

## Recevoir d'une console de lumière

Un `ArtnetInputNode` lit un univers : les canaux 1 à 8 deviennent les sorties `ch1` à `ch8`, de 0 à 1. La console peut ainsi piloter ton image. Pour lire plus de canaux, augmente **Channel Count** (512 au plus).

## Un mur de LED

Un [ArtnetVideoMapperNode](../reference/noeuds-envois.md#artnetvideomappernode) envoie une image sur des LED :

1. Relie à `source_texture` un nœud qui fabrique une texture, comme `NoiseTextureNode` ou `SpectrogramTextureNode`. Une vidéo reliée ici n'envoie rien : elle fabrique une matière.
2. Règle l'adresse du contrôleur et le nombre de LED en largeur et en hauteur.
3. Choisis le sens du câblage (`pixel_layout`) et l'ordre des couleurs (`pixel_format`).

Un univers porte 170 LED en `RGB` ou `BGR`, 128 en `RGBW`. S'il en faut plus, les univers suivants sont pris tout seuls. Éteindre le nœud éteint les LED.

> Les envois ont été vérifiés sur le réseau de l'ordinateur par les essais du programme, sans vrai projecteur.
