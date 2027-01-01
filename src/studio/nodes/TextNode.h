#pragma once

#include "../../core/Gl.h"
#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../render/Drawable.h"
#include "../render/OwnMatter.h"
#include "../render/WordPicture.h"
#include "../../fx/OwnedTexture.h"

#include <OgreMesh.h>

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Un texte en volume ou à plat, dont chaque lettre bouge pour elle-même (text.glsl). Une liste de mots change en musique ;
/// le texte se répète en lignes qui défilent et se coupe en tranches. Le mot du moment est aussi donné en image
/// (`texture_out`), pour un tunnel, un fluide, les faces d'un objet…
class TextNode : public AnimationNode {
public:
    TextNode(const std::string& name, Ogre::SceneManager* scene);
    ~TextNode() override;
    void update() override;
    void restartAt(double seconds) override;
    void holdCount() override { if (!mHeld) mHeld = mByHand; }
    void giveCountBack() override { if (mHeld) mByHand = *std::exchange(mHeld, std::nullopt); }
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "TextNode"; }

private:
    /// Un mot prêt à dessiner. Sans maillage : il n'a aucune lettre à montrer.
    struct Word {
        Ogre::MeshPtr mesh;
        Ogre::Vector2 low = Ogre::Vector2::ZERO, high = Ogre::Vector2::ZERO;
    };

    float in(const char* name) const;
    int pick(const char* name) const;
    /// Une mise en page : la place du texte dans son cadre, ses lignes et ses tranches.
    struct Layout {
        float wide, high;                       ///< d'un exemplaire du mot ; 0 : la hauteur choisie
        bool stretch = false;
        int lines = 1, copies = 1, slices = 1;
        float rowGap = 0.0f, columnGap = 0.0f, shift = 0.0f;
        Ogre::Vector2 at = Ogre::Vector2::ZERO;
        float turn = 0.0f;
    };
    Layout asSet() const;
    Layout drawn(long long number, const Word& word) const;
    void readWords();
    void choose(double beat);
    const Word* wordAt(std::size_t index);
    Word build(const std::string& text);
    void clearWords();
    /// Peint l'image du mot, si un nœud la prend ou si elle seule est demandée.
    void paint(const Word* word);
    bool inScene() const;
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody;
    std::unique_ptr<OwnMatter> mMatter;
    std::unique_ptr<ColorSetting> mColor, mGround;
    ParamSpec mSpec;
    Pace mPace, mSlide;

    std::string mSettings, mListed;             // ce qui a servi à bâtir les mots, et leur liste telle qu'écrite
    std::vector<std::string> mList;
    std::map<std::string, Word> mWords;
    Ogre::Mesh* mWorn = nullptr;
    std::size_t mNow = 0;
    long long mCount = 0, mByHand = 0, mDrawnTo = 0;
    std::size_t mDrawnWord = 0;
    double mSince = 0.0;                        // battement où ce mot est arrivé
    bool mAsked = false, mFresh = true;         // `next` appuyé ; liste de mots nouvelle
    std::optional<long long> mHeld;             // mots passés à la main en direct, pendant un export

    std::string mName, mPainted;                // nom public de l'image, et ce qu'elle montre
    OwnedTexture mTexture;
    gl::Program mPaint{"word.frag"};
    std::map<std::string, WordPicture> mPictures;       // un par mot de la liste, préparés d'avance
    unsigned long mLinksSeen = 0;
    bool mTaken = false;                        // un nœud prend l'image
};

} // namespace bbfx
