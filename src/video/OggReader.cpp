#include "OggReader.h"
#include "../core/Language.h"

namespace bbfx {

OggReader::OggReader(const std::string& filename)
    : mFilename(filename)
{
    mFile.open(filename, std::ios::binary);
    if (!mFile.is_open()) {
        throw OggException(trWith("Cannot open file: {}", filename));
    }
    ogg_sync_init(&mSyncState);
}

OggReader::~OggReader() {
    if (mStreamInitialized) ogg_stream_clear(&mStreamState);
    ogg_sync_clear(&mSyncState);
}

void OggReader::readPage(ogg_page& page) {
    constexpr long kChunk = 4096;
    while (true) {
        while (ogg_sync_pageout(&mSyncState, &page) != 1) {
            mFile.read(ogg_sync_buffer(&mSyncState, kChunk), kChunk);
            if (mFile.gcount() == 0) throw OggEOF();
            ogg_sync_wrote(&mSyncState, static_cast<long>(mFile.gcount()));
        }
        mPageOffset = consumedOffset() - page.header_len - page.body_len;
        if (!mStreamInitialized) {
            if (!isWantedTrack(page)) continue;
            ogg_stream_init(&mStreamState, ogg_page_serialno(&page));
            mStreamInitialized = true;
        }
        if (ogg_page_serialno(&page) != mStreamState.serialno) continue;
        ogg_stream_pagein(&mStreamState, &page);
        return;
    }
}

void OggReader::readPacket(ogg_packet& packet) {
    mPacketOffset = mPageOffset;    // page déjà entamée
    while (true) {
        // Tant qu'aucune page n'est lue, la piste n'existe pas : elle ne s'interroge pas.
        const int found = mStreamInitialized ? ogg_stream_packetout(&mStreamState, &packet) : 0;
        if (found == 1) return;
        if (found < 0) continue;    // trou dans le fichier : la suite est lisible
        ogg_page page;
        readPage(page);
        // Un gros paquet se poursuit sur plusieurs pages : c'est la première qui compte.
        if (!ogg_page_continued(&page)) mPacketOffset = mPageOffset;
    }
}

std::int64_t OggReader::consumedOffset() {
    mFile.clear();      // tellg() rend -1 après une fin de fichier
    return static_cast<std::int64_t>(mFile.tellg()) - (mSyncState.fill - mSyncState.returned);
}

void OggReader::rawseek(std::int64_t offset) {
    mFile.clear();
    mFile.seekg(offset, std::ios::beg);
    ogg_sync_reset(&mSyncState);
    if (mStreamInitialized) ogg_stream_reset(&mStreamState);
    mPageOffset = mPacketOffset = offset;
}

} // namespace bbfx
