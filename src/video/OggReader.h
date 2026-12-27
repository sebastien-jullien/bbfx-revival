#pragma once

#include <ogg/ogg.h>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

namespace bbfx {

class OggEOF : public std::runtime_error {
public:
    OggEOF() : std::runtime_error("End of Ogg stream") {}
};

class OggException : public std::runtime_error {
public:
    explicit OggException(const std::string& msg) : std::runtime_error(msg) {}
};

/// Lit les paquets d'une piste d'un fichier Ogg. Les autres pistes (son, index) sont ignorées.
class OggReader {
public:
    explicit OggReader(const std::string& filename);
    virtual ~OggReader();
    OggReader(const OggReader&) = delete;
    OggReader& operator=(const OggReader&) = delete;

    /// Paquet suivant ; lance `OggEOF` à la fin du fichier.
    void readPacket(ogg_packet& packet);
    /// Reprend la lecture à la page qui commence à `offset`.
    void rawseek(std::int64_t offset);

    const std::string& getFilename() const { return mFilename; }

protected:
    /// Vrai pour la première page de la piste à lire.
    virtual bool isWantedTrack(const ogg_page& firstPage) const = 0;
    /// Page où commence le dernier paquet lu.
    std::int64_t packetOffset() const { return mPacketOffset; }
    /// Endroit du fichier jusqu'où tout a été lu.
    std::int64_t consumedOffset();

    std::string mFilename;

private:
    /// Page suivante de la piste choisie.
    void readPage(ogg_page& page);

    std::ifstream mFile;
    ogg_sync_state mSyncState{};
    ogg_stream_state mStreamState{};   // valide après la première page (mStreamInitialized)
    bool mStreamInitialized = false;
    std::int64_t mPageOffset = 0;
    std::int64_t mPacketOffset = 0;
};

} // namespace bbfx
