#pragma once

#include <string>
#include <vector>
#include <optional>
#include <nlohmann/json_fwd.hpp>

namespace bbfx {

enum class ParamType {
    FLOAT, INT, BOOL, STRING, ENUM, COLOR, VEC3,
    MESH, TEXTURE, MATERIAL, SHADER, PARTICLE, COMPOSITOR
};

struct ParamDef {
    std::string name;
    std::string label;      // display label (defaults to name if empty)
    ParamType type = ParamType::FLOAT;

    // Current values
    float floatVal = 0.0f;
    int intVal = 0;
    bool boolVal = false;
    std::string stringVal;
    float colorVal[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    float vec3Val[3] = {0.0f, 0.0f, 0.0f};

    // Constraints
    float minVal = 0.0f;
    float maxVal = 1.0f;
    float stepVal = 0.01f;
    std::vector<std::string> choices;  // for ENUM, MESH, TEXTURE, etc.

    // v3.5.2 Sprint S6 Lot W — UX metadata (set by node ctor; not serialized,
    // schema-level fields).
    std::string tooltip;     // hover text shown in InspectorPanel; empty = no tooltip
    bool readOnly = false;   // when true, InspectorPanel renders STRING values as
                              // disabled text (not InputText). Used for mirror fields:
                              // target_entity, material_out, texture_out, current_texture, ...
    bool creationOnly = false; // choisi à la création du nœud (fichier vidéo, shaders) :
                               // enregistré et rendu à la fabrique, plus modifiable ensuite.

    bool given = false;        // écrit par un projet ou un preset, et non laissé à sa valeur d'office.

    bool open = false;         // ses choix viennent d'un appareil : un nom absent aujourd'hui reste valable.

    bool hidden = false;       // a son propre éditeur : l'Inspecteur ne montre pas le champ brut.

    const char* fileFilter = nullptr;  // fichier à choisir sur le disque : filtre de la boîte de dialogue
                                       // (couples « nom\0motif\0 »). La valeur n'est posée qu'entière.

    const std::string& displayLabel() const { return label.empty() ? name : label; }
};

class ParamSpec {
public:
    void addParam(const ParamDef& def);
    ParamDef* getParam(const std::string& name);
    const ParamDef* getParam(const std::string& name) const;
    const std::vector<ParamDef>& getParams() const { return mParams; }
    std::vector<ParamDef>& getParams() { return mParams; }
    bool empty() const { return mParams.empty(); }

    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);

private:
    std::vector<ParamDef> mParams;
};

} // namespace bbfx
