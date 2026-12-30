#include "TheoraReader.h"
#include "../core/Language.h"
#include <cstring>
#include <filesystem>
#include <iostream>
#include <optional>

namespace bbfx {

TheoraReader::TheoraReader(const std::string& filename)
    : OggReader(filename)
{
    th_info_init(&mInfo);
    th_comment_init(&mComment);
}

TheoraReader::~TheoraReader() {
    if (mDecoder) th_decode_free(mDecoder);
    if (mSetup) th_setup_free(mSetup);
    th_comment_clear(&mComment);
    th_info_clear(&mInfo);
}

bool TheoraReader::isWantedTrack(const ogg_page& firstPage) const {
    return firstPage.body_len >= 7 && std::memcmp(firstPage.body, "\x80theora", 7) == 0;
}

void TheoraReader::resetDecoder() {
    if (mDecoder) th_decode_free(mDecoder);
    mDecoder = th_decode_alloc(&mInfo, mSetup);
    mFrameIndex = -1;
}

void TheoraReader::readHeaders() {
    ogg_packet packet;
    for (int headers = 0; headers < 3;) {
        try {
            readPacket(packet);
        } catch (const OggEOF&) {
            throw OggException(getFileSize() == 0 ? trWith("The file is empty: {}", getFilename())
                                                  : trWith("Not a Theora video, or a truncated one: {}", getFilename()));
        }
        const int ret = th_decode_headerin(&mInfo, &mComment, &mSetup, &packet);
        if (ret < 0) throw OggException(trWith("Not a Theora video, or a damaged one: {}", getFilename()));
        if (ret > 0) ++headers;
    }
    resetDecoder();
    if (!mDecoder) throw OggException(trWith("Unsupported or damaged Theora video: {}", getFilename()));
    mDataStartOffset = consumedOffset();
    requireSeekMap();
    if (mSeekMap.empty()) throw OggException(trWith("No readable frame in this video: {}", getFilename()));
}

bool TheoraReader::readFrame(th_ycbcr_buffer ycbcr) {
    ogg_packet packet;
    while (true) {
        try {
            readPacket(packet);
        } catch (const OggEOF&) {
            return false;
        }
        if (packet.bytes > 0 && (packet.packet[0] & 0x80)) continue;    // en-tête
        // Image répétée ou paquet abîmé : la dernière image reste jusqu'à la suivante lisible.
        if (th_decode_packetin(mDecoder, &packet, nullptr) != 0) continue;
        ++mFrameIndex;
        return getCurrentFrame(ycbcr);
    }
}

bool TheoraReader::getCurrentFrame(th_ycbcr_buffer ycbcr) {
    return mDecoder && mFrameIndex >= 0 && th_decode_ycbcr_out(mDecoder, ycbcr) == 0;
}

bool TheoraReader::startAt(int keyframe) {
    rawseek(mSeekMap.at(keyframe).fileOffset);
    resetDecoder();
    if (!mDecoder) return false;
    // La page peut commencer par des images précédentes, et même par une autre image clé.
    int before = mSeekMap.keyframesBeforeInPage(keyframe);
    ogg_packet packet;
    try {
        do readPacket(packet);
        while ((packet.bytes > 0 && (packet.packet[0] & 0x80)) || th_packet_iskeyframe(&packet) != 1 || before-- > 0);
    } catch (const OggEOF&) {
        return false;
    }
    if (th_decode_packetin(mDecoder, &packet, nullptr) != 0) return false;
    mFrameIndex = keyframe;
    return true;
}

bool TheoraReader::seekToFrameIndex(int index) {
    if (index < 0 || index >= getTotalFrameCount() || !startAt(mSeekMap.keyframeBefore(index))) return false;
    return decodeFrame(index);
}

bool TheoraReader::decodeFrame(int index) {
    if (index < 0 || index >= getTotalFrameCount()) return false;
    // Repartir d'une image clé demande un décodeur neuf : on continue si elle est toute proche.
    constexpr int kNear = 8;
    const int key = mSeekMap.keyframeBefore(index);
    if ((index < mFrameIndex || key > mFrameIndex + kNear) && !startAt(key)) return false;
    th_ycbcr_buffer ycbcr;
    while (mFrameIndex < index)
        if (!readFrame(ycbcr)) return false;
    return mFrameIndex == index;
}

void TheoraReader::requireSeekMap() {
    const auto cacheFile = TheoraSeekMap::cacheFilename(getFilename());
    if (mSeekMap.deserialize(cacheFile, getFileSize())) return;
    buildSeekMap();
    mSeekMap.serialize(cacheFile, getFileSize());
}

void TheoraReader::buildSeekMap() {
    // Une vidéo retournée porte des heures qui reculent : ses paquets se comptent.
    if (!indexFrames(true)) indexFrames(false);
    rawseek(mDataStartOffset);
    resetDecoder();
    std::cout << "[theora] " << getFilename() << ": " << mSeekMap.size() << " frames indexed" << std::endl;
}

bool TheoraReader::indexFrames(bool stamped) {
    // Presque rien n'est décodé : un paquet est une image, et son premier octet dit laquelle. Seuls les plus
    // petits passent au décodeur, qui reconnaît celles où rien ne change.
    constexpr long kTiny = 256;
    mSeekMap = {};
    rawseek(mDataStartOffset);
    resetDecoder();
    ogg_packet packet;
    const double length = mInfo.fps_numerator && mInfo.fps_denominator ? static_cast<double>(mInfo.fps_denominator) / mInfo.fps_numerator : 1.0 / getFrameRate();
    std::int64_t count = 0;
    std::optional<std::int64_t> origin;     // un extrait garde les heures de la vidéo d'où il vient
    try {
        while (true) {
            readPacket(packet);
            if (packet.bytes > 0 && (packet.packet[0] & 0x80)) continue;    // en-tête
            const int kind = packet.bytes > kTiny ? 0 : th_decode_packetin(mDecoder, &packet, nullptr);
            if (kind != 0 && kind != TH_DUPFRAME) continue;
            ++count;
            // Certains programmes n'écrivent pas une image qui se répète : seule l'heure inscrite dans le fichier la compte.
            if (stamped && packet.granulepos >= 0) {
                const std::int64_t place = th_granule_frame(mDecoder, packet.granulepos) + 1;
                if (!origin) origin = place - count;
                if (place - *origin < count) return false;
                count = place - *origin;
            }
            // Une image répétée prolonge la précédente.
            if (kind == 0)
                mSeekMap.addFrame(packetOffset(), static_cast<float>(static_cast<double>(count - 1) * length), th_packet_iskeyframe(&packet) == 1);
        }
    } catch (const OggEOF&) {
        // tout le fichier est parcouru
    }
    mSeekMap.finish(static_cast<float>(static_cast<double>(count) * length), getFrameRate());
    return true;
}

std::size_t TheoraReader::getFileSize() const {
    std::error_code ignored;
    const auto size = std::filesystem::file_size(getFilename(), ignored);
    return ignored ? 0 : static_cast<std::size_t>(size);
}

float TheoraReader::getFrameRate() const {
    if (mInfo.fps_numerator == 0 || mInfo.fps_denominator == 0) return 30.0f;
    return static_cast<float>(mInfo.fps_numerator) / static_cast<float>(mInfo.fps_denominator);
}

} // namespace bbfx
