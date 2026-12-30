#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/NodeSettings.h"
#include "../../core/ParamSpec.h"
#include "../render/OwnMatter.h"
#include "../../fx/MeshSurfaces.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {

class SceneObjectNode;

/// Une image par face d'un objet 3D, pour habiller un support de projection : un cube, une façade, des panneaux.
///
/// Une face est une partie du modèle. Une partie nommée `rest` n'en est pas une : elle garde sa matière. Les images reliées
/// se suivent d'une face à l'autre et recommencent quand il y a plus de faces ; elles peuvent avancer en musique, ou n'en
/// montrer qu'une sur tout l'objet. L'objet les pose lui-même, par-dessus sa matière (`SceneObjectNode::dress`).
class FacesNode : public AnimationNode {
public:
    static constexpr int kPictures = 8;

    explicit FacesNode(const std::string& name);
    void update() override;
    void onLinkChanged() override;
    void cleanup() override;
    std::string getTypeName() const override { return "FacesNode"; }

    /// Celui qui donne ses images à cet objet : le dernier relié, s'il est allumé et s'il a une image.
    static FacesNode* wornBy(const AnimationNode& object);
    /// Pose les images sur les faces ; `under` : la matière que porte l'objet.
    void paint(SceneObjectNode& object, const std::string& under);

private:
    struct Shown { std::string picture; bool seeThrough = false; };
    /// Ce que porte un objet relié.
    struct Worn {
        unsigned rank = 0;                                  ///< le plus grand est le dernier relié
        int version = -1;                                   ///< modèle pour lequel le reste a été fait
        std::vector<std::unique_ptr<OwnMatter>> matters;    ///< une par partie ; vide : pas une face
        std::vector<PictureSpan> spans;
    };
    void followLinks();
    void study(const SceneObjectNode& object, Worn& worn) const;

    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mEdge;
    std::vector<Shown> mPictures;           ///< les images reliées, dans l'ordre des entrées
    std::map<std::string, Worn> mWorn;
};

} // namespace bbfx
