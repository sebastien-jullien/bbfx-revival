#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../../light/LightLayer.h"
#include "LightPatterns.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {

/// Motif de lumière : une couche calculée à la vraie place de chaque cellule. Course, onde, scintillement, spectre… conduits
/// par le temps, le son, les coups, un clavier ou la partition.
class LightPatternNode : public AnimationNode, public light::LightLayer {
public:
    explicit LightPatternNode(const std::string& name);
    ~LightPatternNode() override { cleanup(); }
    void update() override;
    void restartAt(double seconds) override;
    void paint(const std::vector<light::CellSite>& sites, std::vector<light::CellPaint>& paint) override;
    std::string getTypeName() const override { return "LightPatternNode"; }

    /// Points et silences d'un mot en morse : un point dure un, un trait trois.
    static std::vector<bool> morse(const std::string& words);

private:
    float in(const char* name) const;
    int pick(const char* name) const;
    bool isOn(const char* name) const { return mSpec.getParam(name)->boolVal; }
    /// L'avancement voulu et le numéro du passage, d'après ce qui conduit le motif.
    void advance(double beat);
    void hear(double beat);
    /// Relève le son passé, pour ce qui l'emporte avec soi.
    void trace();
    /// Niveau de la bande choisie, il y a `ago` battements.
    float levelAt(double ago) const { return mBand >= 3 ? mEar.loudnessAt(ago) : mEar.levelAt(static_cast<float>(mBand), ago); }
    /// Cache les réglages sans effet sur le motif choisi.
    void showUseful();

    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mColor, mSecond;
    Pace mPace, mSpin;
    Pace mApart, mDrift;                // les files qui se séparent, le courant des nuages
    LightEar mEar;
    LitGroup mGroup;
    pattern::Now mNow;
    pattern::Brush mBrush;
    std::string mWords;                 // mot déjà mis en morse
    bool mNatural = true;               // la direction est celle du motif
    int mBand = 3;                      // bande écoutée : grave, médium, aigu, toutes, une par appareil
    std::vector<std::array<float, 3>> mPast;        // niveaux passés d'une jauge
    std::array<int, 13> mShownFor{};    // ce dont dépendent les réglages montrés
};

} // namespace bbfx
