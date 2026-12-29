#include "TheoraWriter.h"
#include "../core/Language.h"

#include <theora/theoraenc.h>

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace bbfx {

struct TheoraWriter::State {
    std::ofstream file;
    ogg_stream_state stream{};
    th_enc_ctx* encoder = nullptr;
    std::vector<std::uint8_t> planes[3];            // image complétée au multiple de 16
    int across[3]{}, down[3]{}, width = 0, height = 0;
    bool waiting = false;                           // la dernière image attend de savoir si elle est la dernière

    void pages(bool all) {
        ogg_page page;
        while (all ? ogg_stream_flush(&stream, &page) : ogg_stream_pageout(&stream, &page)) {
            file.write(reinterpret_cast<const char*>(page.header), page.header_len);
            file.write(reinterpret_cast<const char*>(page.body), page.body_len);
        }
        if (!file) throw std::runtime_error(tr("the disk refuses the video (full, or read-only)"));
    }
    void packets(bool last) {
        ogg_packet packet;
        while (th_encode_packetout(encoder, last, &packet) > 0) {
            ogg_stream_packetin(&stream, &packet);
            pages(false);
        }
    }
    ~State() {
        if (encoder) th_encode_free(encoder);
        ogg_stream_clear(&stream);
    }
};

TheoraWriter::TheoraWriter(const std::string& path, const Shape& shape) : mState(std::make_unique<State>()) {
    auto& s = *mState;
    s.width = shape.width;
    s.height = shape.height;
    s.file.open(path, std::ios::binary);
    if (!s.file) throw std::runtime_error(trWith("cannot write {}", path));
    ogg_stream_init(&s.stream, 1);

    th_info info;
    th_info_init(&info);
    info.frame_width = static_cast<ogg_uint32_t>((shape.width + 15) & ~15);
    info.frame_height = static_cast<ogg_uint32_t>((shape.height + 15) & ~15);
    info.pic_width = static_cast<ogg_uint32_t>(shape.width);
    info.pic_height = static_cast<ogg_uint32_t>(shape.height);
    info.fps_numerator = static_cast<ogg_uint32_t>(shape.rateTop);
    info.fps_denominator = static_cast<ogg_uint32_t>(shape.rateBottom);
    info.aspect_numerator = info.aspect_denominator = 1;
    info.colorspace = TH_CS_UNSPECIFIED;
    info.pixel_fmt = TH_PF_420;
    info.quality = std::clamp(shape.quality, 0, 63);
    for (info.keyframe_granule_shift = 0; 1 << info.keyframe_granule_shift < shape.keyEvery;) ++info.keyframe_granule_shift;
    s.encoder = th_encode_alloc(&info);
    if (!s.encoder) throw std::runtime_error(tr("this size of picture cannot be encoded"));
    auto every = static_cast<ogg_uint32_t>(std::max(shape.keyEvery, 1));
    th_encode_ctl(s.encoder, TH_ENCCTL_SET_KEYFRAME_FREQUENCY_FORCE, &every, sizeof(every));
    for (int i = 0; i < 3; ++i) {
        s.across[i] = static_cast<int>(info.frame_width) >> (i ? 1 : 0);
        s.down[i] = static_cast<int>(info.frame_height) >> (i ? 1 : 0);
        s.planes[i].resize(static_cast<std::size_t>(s.across[i]) * s.down[i]);
    }
    th_info_clear(&info);

    th_comment comment;
    th_comment_init(&comment);
    ogg_packet packet;
    for (bool first = true; th_encode_flushheader(s.encoder, &comment, &packet) > 0; first = false) {
        ogg_stream_packetin(&s.stream, &packet);
        if (first) s.pages(true);           // la première page ne contient que le premier en-tête
    }
    th_comment_clear(&comment);
    s.pages(true);
}

TheoraWriter::~TheoraWriter() = default;

void TheoraWriter::write(const std::uint8_t* planes) {
    auto& s = *mState;
    if (s.waiting) s.packets(false);
    th_ycbcr_buffer image;
    for (int i = 0; i < 3; ++i) {
        const int width = i ? (s.width + 1) / 2 : s.width, height = i ? (s.height + 1) / 2 : s.height;
        auto* out = s.planes[i].data();
        for (int y = 0; y < s.down[i]; ++y, out += s.across[i]) {       // les bords ajoutés répètent le dernier pixel
            const auto* from = planes + static_cast<std::size_t>(std::min(y, height - 1)) * width;
            std::copy(from, from + width, out);
            std::fill(out + width, out + s.across[i], from[width - 1]);
        }
        planes += static_cast<std::size_t>(width) * height;
        image[i] = {s.across[i], s.down[i], s.across[i], s.planes[i].data()};
    }
    if (th_encode_ycbcr_in(s.encoder, image) != 0) throw std::runtime_error(tr("a picture cannot be encoded"));
    s.waiting = true;
}

void TheoraWriter::finish() {
    auto& s = *mState;
    if (s.waiting) s.packets(true);
    s.waiting = false;
    s.pages(true);
    s.file.close();
    if (!s.file) throw std::runtime_error(tr("the disk refuses the video (full, or read-only)"));
}

} // namespace bbfx
