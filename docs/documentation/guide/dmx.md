# Le DMX et l'Art-Net

L'Art-Net transporte le DMX, le langage des projecteurs de scène, par le réseau. Il faut un boîtier Art-Net entre le réseau et tes projecteurs.

## Commander un projecteur

1. Crée un nœud **Sortie Art-Net**.
2. Règle **Adresse IP** (l'adresse du boîtier), **Univers** et **Nombre de canaux** : le numéro du dernier canal à envoyer. Pour un projecteur de trois canaux à l'adresse 10, écris 12, et sers-toi de **Canal 10** à **Canal 12**.
3. Relie des valeurs à **Canal 1**, **Canal 2**, **Canal 3**… De 0 à 1, elles deviennent 0 à 255.

Exemple : pour un projecteur rouge, vert, bleu à l'adresse 1, **Canal 1** est le rouge, **Canal 2** le vert et **Canal 3** le bleu. Relie l'**Enveloppe** d'un nœud **Déclencheur au battement** à **Canal 1** : il bat en rouge.

L'envoi se fait au plus 44 fois par seconde.

Pour tout éteindre, **PANIC ALL** (Ctrl+Maj+1) met à zéro les canaux sans lien ni piste. Un canal relié, ou animé par la timeline, reprend aussitôt sa valeur : retire d'abord son lien, ou rends sa piste muette. Éteindre ou supprimer le nœud met aussi ses canaux à zéro : les projecteurs s'éteignent. Rallumé, il rend ses valeurs.

## Recevoir d'une console de lumière

Un nœud **Entrée Art-Net** lit un univers : les canaux 1 à 8 deviennent les sorties **Canal 1** à **Canal 8**, de 0 à 1. La console peut ainsi piloter ton image. Pour lire plus de canaux, augmente **Nombre de canaux** (512 au plus).

## Un mur de LED

Un nœud [Vidéo vers LED (Art-Net)](../reference/noeuds-envois.md#vidéo-vers-led-art-net-artnetvideomappernode) envoie une image sur des LED :

1. Relie à **Texture source** un nœud qui fabrique une texture, comme **Texture de bruit** ou **Spectrogramme**. Une vidéo reliée ici n'envoie rien : elle fabrique une matière.
2. Règle l'adresse du contrôleur et le nombre de LED en largeur et en hauteur.
3. Choisis le sens du câblage (**Câblage des LED**) et l'ordre des couleurs (**Ordre des couleurs**).

Un univers porte 170 LED en **RGB** ou **BGR**, 128 en **RGBW**. S'il en faut plus, les univers suivants sont pris tout seuls. Éteindre le nœud éteint les LED.

> Les envois ont été vérifiés sur le réseau de l'ordinateur par les essais du programme, sans vrai projecteur.
