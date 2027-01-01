#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace bbfx::light {

/// Une archive zip lue en mémoire, sans rien poser sur le disque. Elle peut venir de n'importe où : ses noms ne servent
/// jamais de chemin, et ce qu'on en lit est borné. Toute faute lève std::runtime_error.
class ZipBox {
public:
    explicit ZipBox(const std::filesystem::path& file);
    struct Bytes { std::string all; };
    explicit ZipBox(Bytes bytes);                       ///< une archive rangée dans une autre
    ~ZipBox();
    ZipBox(const ZipBox&) = delete;
    ZipBox& operator=(const ZipBox&) = delete;

    struct Entry { std::string name; std::int64_t size = 0; };
    const std::vector<Entry>& entries() const { return mEntries; }
    /// Nul si elle n'y est pas. Les majuscules et le sens des barres ne comptent pas.
    const Entry* find(const std::string& name) const;
    /// Le contenu, `most` octets au plus : au-delà, l'archive est refusée.
    std::string read(const Entry& entry, std::int64_t most) const;

private:
    void open();

    std::string mBytes;
    void* mReader = nullptr;
    std::vector<Entry> mEntries;
};

} // namespace bbfx::light
