#pragma once

#include "OggReader.h"
#include "TheoraSeekMap.h"
#include <theora/theoradec.h>
#include <cstddef>
#include <string>

namespace bbfx {

/// Décode une vidéo Theora, image par image. Les images se désignent par leur numéro.
class TheoraReader : public OggReader {
public:
    explicit TheoraReader(const std::string& filename);
    ~TheoraReader() override;

    void readHeaders();

    /// Décode l'image suivante ; faux en fin de fichier.
    bool readFrame(th_ycbcr_buffer ycbcr);
    /// Amène le décodeur sur l'image `index`, en continuant si elle est proche, sinon depuis
    /// l'image clé qui la précède.
    bool decodeFrame(int index);
    /// Même résultat, toujours depuis l'image clé.
    bool seekToFrameIndex(int index);
    /// Image que tient le décodeur. Ces pointeurs lui appartiennent : ils ne valent que jusqu'à
    /// la prochaine lecture.
    bool getCurrentFrame(th_ycbcr_buffer ycbcr);

    int getTotalFrameCount() const { return mSeekMap.size(); }
    int frameAt(double seconds) const { return mSeekMap.frameAt(seconds); }
    int keyframeBefore(int index) const { return mSeekMap.keyframeBefore(index); }
    /// Milieu de l'affichage d'une image, à l'abri des arrondis.
    double middleOf(int index) const { return (mSeekMap.startOf(index) + mSeekMap.startOf(index + 1)) / 2.0; }

    /// Partie visible de l'image : les bords ajoutés par l'encodeur n'en font pas partie.
    int getWidth() const { return static_cast<int>(mInfo.pic_width); }
    int getHeight() const { return static_cast<int>(mInfo.pic_height); }
    int getLeft() const { return static_cast<int>(mInfo.pic_x); }
    int getTop() const { return static_cast<int>(mInfo.pic_y); }
    float getFrameRate() const;
    float getDuration() const { return static_cast<float>(mSeekMap.startOf(getTotalFrameCount())); }

protected:
    bool isWantedTrack(const ogg_page& firstPage) const override;

private:
    void requireSeekMap();
    void buildSeekMap();
    /// Table d'après les heures du fichier (`stamped`) ou le compte de ses paquets. Faux si ces heures reculent.
    bool indexFrames(bool stamped);
    void resetDecoder();
    bool startAt(int keyframe);
    std::size_t getFileSize() const;

    th_info mInfo;
    th_comment mComment;
    th_setup_info* mSetup = nullptr;
    th_dec_ctx* mDecoder = nullptr;
    TheoraSeekMap mSeekMap;
    std::int64_t mDataStartOffset = 0;
    int mFrameIndex = -1;       ///< image que tient le décodeur
};

} // namespace bbfx
