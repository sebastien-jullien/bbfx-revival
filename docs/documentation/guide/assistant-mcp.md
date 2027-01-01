# Se servir de BBFx depuis un autre programme d'IA

L'[assistant](assistant.md) est dans BBFx. L'inverse marche aussi : un programme d'IA de ton ordinateur, comme Claude Code ou Codex dans leur propre fenêtre, peut voir et commander BBFx. Il passe par le protocole MCP, que beaucoup de ces programmes connaissent.

C'est éteint d'office.

## L'autoriser

1. Ouvre **Fichier > Réglages...**, onglet **Assistant**.
2. Coche **Autoriser les programmes d'IA de ce PC à se servir de BBFx**.
3. Clique sur **Copier la configuration MCP**, puis sur **Enregistrer**.
4. Colle ce texte dans la configuration de l'autre programme, et relance-le.

La configuration ressemble à ceci, avec les vrais dossiers de ton ordinateur :

```json
{
  "mcpServers": {
    "bbfx": {
      "command": "C:\\BBFx\\bbfx-mcp.exe",
      "args": ["--channel", "...\\canal.json", "--docs", "C:\\BBFx\\docs"]
    }
  }
}
```

Où la coller dépend du programme : sa documentation le dit, au mot « MCP ». Ceux qui n'emploient pas ce format demandent les mêmes trois choses : un nom, une commande et ses arguments.

BBFx doit être ouvert pour que l'autre programme le voie. Sinon, celui-ci peut seulement lire cette documentation.

## Ce qu'il peut faire

Il a les mêmes 52 outils que l'assistant, et les mêmes limites : lire le projet, regarder l'image, chercher un effet, construire, régler, jouer. Sept de ces outils servent à [la lumière de scène](assistant.md#avec-la-lumière-de-scène). Aucun n'allume les vrais appareils : ce clic est à toi. Ce qui demande [ton accord](assistant.md#quand-il-demande-ton-accord) affiche la même carte, dans BBFx, avec le nom du programme qui demande.

**Projection > Réseau** montre les derniers gestes demandés, sous **Ce que les programmes d'IA ont demandé**.

## La sécurité

- Aucun autre ordinateur ne peut entrer : la liaison ne sort pas du tien.
- Elle a une clé, tirée au hasard à chaque ouverture de BBFx, que seul ton compte peut lire.
- Décocher la case ferme la liaison aussitôt.

Ce chemin n'est pas celui du [port de commandes](plusieurs-pc.md#commander-bbfx-depuis-un-autre-programme), qui exécute du Lua et garde ses propres règles.
