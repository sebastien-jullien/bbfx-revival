# Écrire un nœud

Trois façons, de la plus simple à la plus puissante :

| Façon | Quand |
|---|---|
| **Code Lua** | Un petit calcul, dans un seul projet. |
| **[Un plugin](ecrire-plugin.md)** | Un nœud à réutiliser et à partager. |
| **C++** | Un nœud livré avec BBFx, ou qui demande de la vitesse. |

## Dans le Studio, en Lua

Crée un nœud **Code Lua** (`LuaAnimationNode`). Il reçoit une valeur dans `in` et rend la sienne dans `out`. L'Inspecteur montre son script. Pour plusieurs valeurs en entrée, écris plutôt un [plugin](ecrire-plugin.md).

![Un nœud Code Lua. Le script s'écrit dans l'Inspecteur.](../images/inspector_script.webp)
*Un nœud Code Lua. Le script s'écrit dans l'Inspecteur.*

```lua
local x = node:getInput("in"):getValue()
node:getOutput("out"):setValue(math.sin(x) * 10)
```

`node` est le nœud lui-même. **Appliquer** met le script en marche. Le script est gardé dans le projet.

## En C++

L'exemple est un nœud du programme, `TriggerNode`, qui donne un signal quand une valeur passe un seuil.

**1. Déclare la classe** dans `src/studio/nodes/TriggerNode.h` :

```cpp
class TriggerNode : public AnimationNode {
public:
    explicit TriggerNode(const std::string& name);
    void update() override;
    std::string getTypeName() const override { return "TriggerNode"; }
private:
    ParamSpec mSpec;
    float mPrevValue = 0.0f;
    float mHoldTimer = 0.0f;
};
```

**2. Décris ses réglages et ses ports** dans le constructeur :

```cpp
TriggerNode::TriggerNode(const std::string& name) : AnimationNode(name) {
    ParamDef holdDef; holdDef.name = "hold_time"; holdDef.label = "Hold"; holdDef.type = ParamType::FLOAT;
    holdDef.floatVal = 0.1f; holdDef.minVal = 0; holdDef.maxVal = 5;
    mSpec.addParam(holdDef);
    setParamSpec(&mSpec);

    addInput(new AnimationPort("in", 0.0f));
    addInput(new AnimationPort("threshold", 0.5f));
    addInput(new AnimationPort("dt", 0.016f));
    addOutput(new AnimationPort("trigger", 0.0f));
}
```

**3. Calcule** dans `update()`, appelée une fois par image :

```cpp
void TriggerNode::update() {
    float val = getInputs().at("in")->getValue();
    float thresh = getInputs().at("threshold")->getValue();
    float dt = getInputs().at("dt")->getValue();
    bool above = val >= thresh, prevAbove = mPrevValue >= thresh;

    if (above && !prevAbove) mHoldTimer = mSpec.getParam("hold_time")->floatVal;
    else if (mHoldTimer > 0) mHoldTimer -= dt;

    getOutputs().at("trigger")->setValue(mHoldTimer > 0 ? 1.0f : 0.0f);
    mPrevValue = val;
}
```

**4. Inscris le type** dans `StudioApp::initNodeTypeRegistry` :

```cpp
reg.registerType({"TriggerNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
    [registerInAnimator](const std::string& name, sol::state&) -> AnimationNode* {
        auto* node = new TriggerNode(name);
        registerInAnimator(node);
        auto* rootTime = RootTimeNode::instance();
        auto* animator = Animator::instance();
        if (rootTime && animator && node->getInputs().count("dt"))
            animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
        return node;
    }});
```

Ajoute `#include "nodes/TriggerNode.h"` en haut de `StudioNodeTypes.cpp` et le fichier `.cpp` à `CMakeLists.txt`, puis compile. Le nœud apparaît dans le menu **Créer un nœud**, catégorie **Signaux**.

> Cet extrait est raccourci : le vrai fichier a aussi le réglage `mode` et la sortie `gate`.

## Les genres de réglages

`FLOAT`, `INT`, `BOOL`, `STRING`, `ENUM`, `COLOR`, `VEC3`, `MESH`, `TEXTURE`, `MATERIAL`, `SHADER`, `PARTICLE`, `COMPOSITOR`.

| Champ | Effet |
|---|---|
| `label` | Nom affiché, en anglais. |
| `tooltip` | Aide au survol. |
| `floatVal`, `intVal`, `boolVal`, `colorVal`, `vec3Val`, `stringVal` | Valeur d'office, selon le genre. `stringVal` sert à tous les autres : `STRING`, `ENUM`, `MESH`, `TEXTURE`… |
| `minVal`, `maxVal` | Bornes du curseur : 0 et 1 si tu ne dis rien. |
| `choices` | Choix d'un `ENUM`. |
| `readOnly` | Affiché, mais pas modifiable. |
| `creationOnly` | Choisi à la création du nœud. Ajoute `readOnly`, sinon l'Inspecteur le laisse modifier. |
| `fileFilter` | Sorte de fichiers proposée. |

Un réglage ne se relie pas. Pour piloter un `FLOAT` ou un `INT` depuis le graphe, la timeline ou le MIDI, ajoute une entrée du même nom et lis-la dans `update()` : le curseur de l'Inspecteur l'écrit aussi.

### En peu de lignes

`NodeSettings` (`src/core/NodeSettings.h`) déclare d'un coup le réglage, l'entrée du même nom et leur aide :

```cpp
NodeSettings(*this, mSpec)
    .number("dimmer", "Dimmer", 1.0f, 0.0f, 1.0f, "Master of every fixture linked to this group")
    .choice("blend", "Blend", "multiply", light::blendNames(), "How the color of the group covers what is already on the fixtures");
setParamSpec(&mSpec);
```

`number`, `place` et `link` donnent des entrées, que le graphe peut conduire. `count`, `choice`, `toggle` et `text` donnent des réglages seuls.

## Agir sur un objet

Ajoute une entrée marquée comme lien d'objet, puis retrouve l'objet :

```cpp
addInput(new AnimationPort("entity", 0.0f, true));
// …
auto sources = Animator::instance()->getSourceNodes(getInputs().at("entity"));
```

Regarde `TextureNode` et sa classe mère, `Covering`, pour un exemple complet : c'est `Covering` qui retrouve l'objet, et qui le remet en place quand le lien est retiré.

## Une couche de lumière

Un nœud qui éclaire des [appareils](../guide/lumiere-scene.md) hérite aussi de `light::LightLayer` (`src/light/LightLayer.h`), et a une sortie `light`. Son utilisateur la relie à l'entrée `light` d'un ou plusieurs `FixtureNode`. Chaque groupe d'appareils appelle alors `paint` :

```cpp
void LightGroupNode::paint(const std::vector<light::CellSite>& sites, std::vector<light::CellPaint>& paint) {
    for (auto& cell : paint) light::blend(mBlend, mAmount, mPaint, cell);
}
```

- `sites` donne la place de chaque cellule dans la scène, son rang dans l'appareil et le rang de l'appareil.
- `paint` contient déjà ce qu'ont fait les couches d'avant. Peins par-dessus, avec `light::blend`.
- Un appareil sans cellules en compte une : sa lentille.
- Ne garde rien d'une image à l'autre qui ne vienne du battement ou de la musique : deux exports doivent être pareils.
- N'envoie rien toi-même. La même couleur va à l'image et aux vrais appareils.

`LightGroupNode` est le plus court exemple. `LightPatternNode` emploie `LitGroup` pour qu'un motif traverse plusieurs groupes.

## Avant de finir

- Une vitesse se multiplie par `dt`.
- Le nœud se remet en ordre quand on l'éteint (redéfinis `setEnabled`, en appelant d'abord celle d'`AnimationNode`) et quand on le supprime (redéfinis `cleanup`).
- Un essai le couvre dans `lua/tests`.
- Son nom, ses entrées, ses réglages et leurs aides sont traduits dans `resources/lang/fr.json`. `python tools/lang/check.py` dit ce qui manque.
- Ses textes sont ajoutés à [cette documentation](documentation.md).
