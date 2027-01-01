#include "ZipBox.h"

#include "../core/Language.h"

#include <mz.h>
#include <mz_strm.h>
#include <mz_zip.h>
#include <mz_zip_rw.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace bbfx::light {

namespace {

constexpr std::int64_t kLargestFile = 512LL << 20;
constexpr std::size_t kMostEntries = 20000;

std::string plainName(std::string name) {
    for (char& c : name) c = c == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}

} // namespace

ZipBox::ZipBox(Bytes bytes) : mBytes(std::move(bytes.all)) { open(); }

ZipBox::ZipBox(const std::filesystem::path& file) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(file, ec);
    if (ec) throw std::runtime_error(tr("The file cannot be opened."));
    if (size > static_cast<std::uintmax_t>(kLargestFile)) throw std::runtime_error(tr("The file is too large."));
    std::ifstream in(file, std::ios::binary);
    mBytes.resize(static_cast<std::size_t>(size));
    if (!in || !in.read(mBytes.data(), static_cast<std::streamsize>(mBytes.size()))) throw std::runtime_error(tr("The file cannot be opened."));
    open();
}

void ZipBox::open() {
    const auto fail = [this] {
        if (mReader) mz_zip_reader_delete(&mReader);
        throw std::runtime_error(tr("This file is not an archive, or it is damaged."));
    };
    mReader = mz_zip_reader_create();
    if (!mReader || mBytes.empty() || mBytes.size() > static_cast<std::size_t>(kLargestFile)
        || mz_zip_reader_open_buffer(mReader, reinterpret_cast<const std::uint8_t*>(mBytes.data()), static_cast<std::int32_t>(mBytes.size()), 0) != MZ_OK) fail();
    auto step = mz_zip_reader_goto_first_entry(mReader);
    while (step == MZ_OK) {
        mz_zip_file* info = nullptr;
        if (mz_zip_reader_entry_get_info(mReader, &info) != MZ_OK || !info || !info->filename || mEntries.size() >= kMostEntries) fail();
        if (mz_zip_reader_entry_is_dir(mReader) != MZ_OK) mEntries.push_back({info->filename, info->uncompressed_size});
        step = mz_zip_reader_goto_next_entry(mReader);
    }
    if (step != MZ_END_OF_LIST) fail();
}

ZipBox::~ZipBox() {
    if (!mReader) return;
    mz_zip_reader_close(mReader);
    mz_zip_reader_delete(&mReader);
}

const ZipBox::Entry* ZipBox::find(const std::string& name) const {
    const auto wanted = plainName(name);
    const auto found = std::find_if(mEntries.begin(), mEntries.end(), [&](const Entry& e) { return plainName(e.name) == wanted; });
    return found == mEntries.end() ? nullptr : &*found;
}

std::string ZipBox::read(const Entry& entry, std::int64_t most) const {
    if (entry.size < 0 || entry.size > most) throw std::runtime_error(trWith("{} is too large.", entry.name));
    if (mz_zip_reader_locate_entry(mReader, entry.name.c_str(), 0) != MZ_OK || mz_zip_reader_entry_open(mReader) != MZ_OK)
        throw std::runtime_error(trWith("{} cannot be read in the archive.", entry.name));
    // La taille annoncée peut mentir : c'est ce qui sort qui compte.
    std::string out;
    std::vector<char> piece(64 * 1024);
    std::int32_t got = 0;
    while ((got = mz_zip_reader_entry_read(mReader, piece.data(), static_cast<std::int32_t>(piece.size()))) > 0) {
        out.append(piece.data(), static_cast<std::size_t>(got));
        if (static_cast<std::int64_t>(out.size()) > most) break;
    }
    const auto closed = mz_zip_reader_entry_close(mReader);                                 // c'est là que l'empreinte est comparée
    if (static_cast<std::int64_t>(out.size()) > most) throw std::runtime_error(trWith("{} is too large.", entry.name));
    if (got < 0 || closed != MZ_OK) throw std::runtime_error(trWith("{} cannot be read in the archive.", entry.name));
    return out;
}

} // namespace bbfx::light
