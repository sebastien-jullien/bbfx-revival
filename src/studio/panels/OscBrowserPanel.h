#pragma once
#include <cstddef>
#include <map>
#include <string>

namespace bbfx {

/// Panel showing auto-discovered OSC addresses in a tree view.
class OscBrowserPanel {
public:
    void render();

private:
    /// Une adresse comme « /foo/bar » : une branche par partie.
    struct Branch {
        std::map<std::string, Branch> children;
        std::string fullPath;
        bool address = false;       ///< reçue telle quelle, et pas seulement début d'une autre
    };
    void read();
    static void show(const std::string& name, const Branch& branch);

    Branch mRoot;
    std::size_t mCount = 0;
    double mNextRead = 0.0;         // relue deux fois par seconde : il peut y en avoir des milliers
};

} // namespace bbfx
