#pragma once

#include <string>

#include <nlohmann/json.hpp>

namespace bbfx {

/// Fenêtre d'export d'un plugin (File > Export Plugin) : la scène, une partie de la scène ou
/// les sorties, avec le nom, l'auteur et la licence à lui donner.
class PluginAuthoringDialog {
public:
    enum class Mode { Subgraph, Scene, OutputTemplate };

    /// `content` : graphe {nodes, links}, ou liste des sorties. `origin` dit d'où il vient.
    /// La fenêtre s'ouvre à l'image suivante.
    void open(Mode mode, nlohmann::json content, std::string origin);
    void render();

private:
    void generate();
    std::string blocker() const;

    Mode mMode = Mode::Subgraph;
    nlohmann::json mContent;
    std::string mOrigin;
    bool mOpenRequested = false;

    char mId[128]          = {};
    char mName[65]         = {};      // le manifeste s'arrête à 64
    char mAuthor[128]      = "BBFx Studio user";
    char mVersion[32]      = "1.0.0";
    char mDescription[512] = {};
    int  mLicense          = 0;
    bool mIdEdited         = false;   // sinon il suit l'auteur et le nom
    bool mOverwrite        = false;
    std::string mWritten;             // dossier du plugin écrit
    std::string mLastError;
};

} // namespace bbfx
