# L'assistant avec une clé d'API

Sans Claude Code ni Codex, l'[assistant](assistant.md) peut passer par un service en ligne, ou par un modèle qui tourne sur ton ordinateur. Tout service compatible avec l'API d'OpenAI convient : OpenAI, OpenRouter, LM Studio, Ollama…

> Avec une clé, chaque réponse est facturée par le service, à l'usage. Ce n'est pas un abonnement.

## Le régler

1. Ouvre **Fichier > Réglages...**, onglet **Assistant**.
2. Dans **Qui répond**, choisis **Service en ligne**.
3. Remplis les trois champs :

| Champ | Ce qu'on y met |
|---|---|
| **Adresse** | L'adresse de l'API, donnée par le service. |
| **Clé d'API** | La clé créée dans ton compte. Vide pour un modèle de ton ordinateur. |
| **Modèle** | Le nom du modèle, exactement comme le service l'écrit. |

4. Clique sur **Vérifier**, puis sur **Enregistrer**.

Quelques adresses :

| Service | Adresse |
|---|---|
| OpenAI | `https://api.openai.com/v1` |
| OpenRouter | `https://openrouter.ai/api/v1` |
| LM Studio, sur ce PC | `http://localhost:1234/v1` |
| Ollama, sur ce PC | `http://localhost:11434/v1` |

L'adresse doit commencer par `https://`, sauf pour un programme de ton ordinateur.

## Choisir un modèle

L'assistant travaille avec des outils : il lui faut un modèle qui sait s'en servir. S'il ne sait pas, BBFx le dit. Un modèle qui ne sait pas regarder une image convient aussi : l'assistant continue sans photo, et juge l'image avec des mesures.

Un petit modèle qui tourne sur ton ordinateur se trompe plus souvent, et occupe la carte graphique : évite-le pendant un concert.

## Où va la clé

La clé est chiffrée par le système : Windows la lie à ton compte, Linux la confie au trousseau du bureau. Elle n'est ni affichée, ni écrite dans le journal, ni donnée au modèle. Sans trousseau, BBFx prévient et l'oublie en se fermant.

**Oublier la clé** l'efface.

## Ce que ça consomme

Sous chaque réponse, BBFx indique les jetons envoyés et reçus, quand le service les donne. Le prix d'un jeton est sur le site du service.

Un service en ligne ne retient rien : BBFx lui redonne la conversation à chaque question. Une longue conversation coûte donc de plus en plus cher. Pour un nouveau sujet, clique sur **Nouvelle**.
