# L'assistant

L'assistant connaît BBFx. Il répond à tes questions, cherche un effet dans la bibliothèque, construit et règle une scène avec toi, et trouve pourquoi quelque chose ne marche pas. Il agit dans BBFx : tu vois l'image changer.

![Le panneau Assistant.](../images/p_assistant.webp)
*Le panneau Assistant.*

## Ce qu'il te faut

L'assistant n'est pas dans BBFx : il passe par un programme que tu as déjà, avec ton abonnement.

| Qui répond | Ce qu'il faut |
|---|---|
| **Claude Code** | Le programme installé sur ce PC, et connecté à ton compte. |
| **Codex** | Le programme installé sur ce PC, et connecté à ton compte. |
| **Service en ligne** | Une clé d'API : voir [l'assistant avec une clé d'API](assistant-cle.md). |

Une connexion à Internet est nécessaire. Sans assistant, BBFx fonctionne comme avant.

## Le mettre en route

1. Ouvre **Fichier > Réglages...**, onglet **Assistant**.
2. Dans **Qui répond**, choisis ton programme. BBFx propose Codex s'il est installé, sinon Claude Code.
3. Clique sur **Vérifier**. BBFx cherche le programme, vérifie sa connexion, puis lui pose une vraie question.
4. Quand tout est vert, **Utiliser l'assistant** se coche tout seul. Clique sur **Enregistrer**.

Si une ligne est orange, elle dit quoi faire. Les deux cas les plus courants :

- **Claude Code** n'est pas connecté : ouvre un terminal, tape `claude`, puis `/login`.
- **Codex** n'est pas connecté : ouvre un terminal, tape `codex login`.

![Les réglages de l'assistant.](../images/p_settings_assistant.webp)
*Les réglages de l'assistant.*

**Modèle** et **Effort de réflexion** proposent ce que ton programme connaît. **Celui d'office** garde son choix habituel.

## Lui parler

Ouvre le panneau avec **Affichage > Assistant**, le mot **Assistant** au bout de la barre des menus, ou **Ctrl+I**. Écris ta question, puis **Entrée**. **Maj+Entrée** va à la ligne.

Parle-lui comme à quelqu'un qui est assis à côté de toi :

- « Fais-moi un tunnel de néons violets qui accélère sur le refrain. »
- « Ce nœud-là, fais-le pulser avec la grosse caisse, mais doucement. »
- « C'est trop sombre, et ça bouge trop. »
- « Mets la molette 3 de mon contrôleur sur la vitesse. »
- « Pose huit lyres en arc au-dessus du groupe, et fais-les balayer. »
- « Pourquoi mon image est noire ? »
- « Où est-ce que je règle la latence du son ? »

Il sait quel projet est ouvert, quel panneau tu regardes et quels nœuds tu as choisis : « celui-là » veut dire le nœud choisi. Avant ta première question, le panneau propose des exemples adaptés à la situation.

La réponse s'écrit sous tes yeux. Entre les phrases, une ligne discrète dit ce qu'il fait : a lu le graphe, a regardé l'image, a créé des nœuds. Clique dessus pour voir le détail. Un lien dans sa réponse ouvre un panneau, choisit un nœud ou montre une page de cette documentation.

**Arrêter** interrompt la réponse. Si tu écris pendant qu'il répond, ta question attend son tour.

## Revenir en arrière

Presque tout ce qu'il change s'annule.

- **Annuler cette réponse**, sous la réponse, remet le projet comme il était avant elle.
- **Ctrl+Z** l'annule aussi : une réponse compte pour un seul geste dans l'[historique](projets.md#annuler). Si tu as changé quelque chose pendant qu'il travaillait, ton geste a sa propre ligne.

## Quand il demande ton accord

Certaines choses ne s'annulent pas, ou se voient dehors. Il s'arrête alors et affiche une carte, avec **Accepter** et **Refuser**. C'est BBFx qui écrit la carte, pas l'assistant : elle dit exactement ce qui va se passer.

| Il veut… | La carte montre |
|---|---|
| ouvrir, changer ou fermer une sortie | l'écran, le plein écran, la taille de l'image |
| ouvrir un projet, un modèle ou un show | son nom ; un travail non enregistré pose sa question habituelle |
| enregistrer le projet, ou en faire une vidéo | le fichier, la durée, la taille |
| écrire du code Lua | le code entier : lis-le avant d'accepter |
| changer l'image en [mode Performance](performance.md) | le geste ; ce réglage se décoche dans **Réglages** |

Sans réponse au bout de dix minutes, la carte est refusée.

Il ne peut jamais effacer un fichier, installer ou retirer un plugin, publier quoi que ce soit, ouvrir l'accès à distance, allumer de vrais appareils de lumière, ni changer ses propres réglages.

## Avec la lumière de scène

L'assistant connaît les [appareils de lumière](lumiere-scene.md) et leur bibliothèque.

| Il peut | Par exemple |
|---|---|
| chercher un appareil | « Quelles lyres de cette marque connais-tu ? » |
| poser des appareils et les viser | « Mets quatre panneaux ELIDY derrière le chanteur. » |
| poser un motif, une image ou une vidéo dessus | « Fais courir une vague bleue de gauche à droite. » |
| lire et changer les adresses | « Pourquoi ces deux groupes s'allument ensemble ? » |
| garder un état lumineux et le rappeler | « Garde ça sous le nom Refrain. » |
| jouer du pupitre | « Fais le noir. » |

Ce qu'il pose et règle s'annule. Un geste du pupitre ne s'annule pas : rappeler un état, faire le noir, baisser le **Général**. Demande-lui le contraire, ou fais-le toi-même.

Il ne peut pas allumer l'envoi, choisir un boîtier, ni changer la limite d'éclats. Il ne voit pas l'adresse de tes boîtiers. Tout cela se fait à la main, dans le panneau **Lumières**.

> Si tu as cliqué sur **Envoyer aux appareils**, les vrais appareils suivent ce qu'il change, comme quand tu le fais toi-même. Coupe l'envoi avant de le laisser essayer.

## Ce qui sort de ton ordinateur

Avant la première question, le panneau le rappelle : ce que tu écris part chez le fournisseur de ton programme, avec les noms de ton projet, et une photo de l'image quand l'assistant la regarde. Tes fichiers, tes vidéos, ta musique et tes clés restent sur ton ordinateur.

BBFx lance Claude Code ou Codex sans leurs propres outils : ils ne peuvent ni lire tes fichiers, ni lancer une commande, ni aller sur Internet. Ils ne voient que ce que BBFx leur donne.

## Les conversations

**Conversations**, en haut du panneau, montre celles d'avant. Une conversation se reprend là où elle en était, même après avoir fermé BBFx. Un clic droit permet de la **Renommer...**, de l'**Épingler en haut**, de l'**Enregistrer en texte** ou de la **Supprimer...**. Le texte va dans `Documents\BBFx\Assistant`.

## Les limites

Dans **Réglages**, onglet **Assistant** :

| Réglage | D'office | Effet |
|---|---|---|
| **Durée maximale d'une réponse (min)** | 10 | Au-delà, la réponse s'arrête avec ce qu'elle a déjà dit et fait. |
| **Outils par réponse** | 60 | Combien de fois il peut regarder, chercher ou modifier avant de conclure. |
| **En mode Performance, me demander avant de changer l'image** | oui | Une carte pour chaque geste qui se verrait à l'écran. |

Chaque question compte dans la limite de ton abonnement. Quand elle est atteinte, l'assistant le dit et propose de continuer avec l'autre programme, s'il est réglé.

## En concert

En mode Performance, le panneau est fermé. **Ctrl+I** l'ouvre à côté de l'image, qui se rétrécit un peu ; les sorties ne changent pas. L'assistant passe après le spectacle : l'image garde sa cadence pendant qu'il réfléchit.

## Aller plus loin

- [L'assistant avec une clé d'API](assistant-cle.md)
- [Se servir de BBFx depuis un autre programme d'IA](assistant-mcp.md)
- [L'assistant ne répond pas](../annexes/depannage.md#lassistant-ne-répond-pas)
