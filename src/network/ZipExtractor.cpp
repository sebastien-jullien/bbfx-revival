#include "network/ZipExtractor.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

// minizip-ng
#include <mz.h>
#include <mz_strm.h>
#include <mz_zip.h>
#include <mz_zip_rw.h>

namespace fs = std::filesystem;

namespace bbfx {

namespace {

// Normalise a zip entry name to forward-slash separators and reject
// dangerous components. Returns empty string if the name is unsafe.
std::string sanitizeEntryName(const std::string& raw,
                              const ZipExtractor::Options& opts) {
    std::string name = raw;
    // Use forward slashes uniformly (some zippers write backslashes).
    std::replace(name.begin(), name.end(), '\\', '/');

    // Absolute path check.
    if (opts.rejectAbsolutePaths) {
        if (!name.empty() && name.front() == '/') return {};
        // Windows drive letter (e.g. "C:/..." or "C:").
        if (name.size() >= 2 && std::isalpha(static_cast<unsigned char>(name[0]))
            && name[1] == ':') {
            return {};
        }
    }

    // Path traversal check: any "../" component anywhere in the path.
    if (opts.rejectPathTraversal) {
        std::string seg;
        std::istringstream iss(name);
        while (std::getline(iss, seg, '/')) {
            if (seg == "..") return {};
        }
    }

    return name;
}

/// Caractères 128 à 255 de la page 850, l'ancien jeu de caractères de Windows en Europe de l'Ouest. La table est ici :
/// sous Linux, celle du système est dans un paquet à part, souvent absent.
constexpr char16_t kPage850[] =
    u"\u00C7\u00FC\u00E9\u00E2\u00E4\u00E0\u00E5\u00E7\u00EA\u00EB\u00E8\u00EF\u00EE\u00EC\u00C4\u00C5"
    u"\u00C9\u00E6\u00C6\u00F4\u00F6\u00F2\u00FB\u00F9\u00FF\u00D6\u00DC\u00F8\u00A3\u00D8\u00D7\u0192"
    u"\u00E1\u00ED\u00F3\u00FA\u00F1\u00D1\u00AA\u00BA\u00BF\u00AE\u00AC\u00BD\u00BC\u00A1\u00AB\u00BB"
    u"\u2591\u2592\u2593\u2502\u2524\u00C1\u00C2\u00C0\u00A9\u2563\u2551\u2557\u255D\u00A2\u00A5\u2510"
    u"\u2514\u2534\u252C\u251C\u2500\u253C\u00E3\u00C3\u255A\u2554\u2569\u2566\u2560\u2550\u256C\u00A4"
    u"\u00F0\u00D0\u00CA\u00CB\u00C8\u0131\u00CD\u00CE\u00CF\u2518\u250C\u2588\u2584\u00A6\u00CC\u2580"
    u"\u00D3\u00DF\u00D4\u00D2\u00F5\u00D5\u00B5\u00FE\u00DE\u00DA\u00DB\u00D9\u00FD\u00DD\u00AF\u00B4"
    u"\u00AD\u00B1\u2017\u00BE\u00B6\u00A7\u00F7\u00B8\u00B0\u00A8\u00B7\u00B9\u00B3\u00B2\u25A0\u00A0";

/// Sans l'indicateur UTF-8, un nom d'archive est écrit en page 850.
std::string entryName(const mz_zip_file& info) {
    if (!info.filename) return {};
    if (info.flag & MZ_ZIP_FLAG_UTF8) return info.filename;
    std::string name;
    for (const char* at = info.filename; *at; ++at) {
        const auto byte = static_cast<unsigned char>(*at);
        const unsigned code = byte < 128 ? byte : kPage850[byte - 128];
        if (code < 0x80) {
            name += static_cast<char>(code);
        } else if (code < 0x800) {
            name += static_cast<char>(0xC0 | code >> 6);
            name += static_cast<char>(0x80 | (code & 0x3F));
        } else {
            name += static_cast<char>(0xE0 | code >> 12);
            name += static_cast<char>(0x80 | (code >> 6 & 0x3F));
            name += static_cast<char>(0x80 | (code & 0x3F));
        }
    }
    return name;
}

/// Écrit un fichier de l'archive, `most` octets au plus. Rend ce qui a été écrit dans `written`.
bool writeEntryContents(void* reader, const fs::path& outPath, int64_t entrySize, int64_t most,
                        int64_t& written, std::string& errOut) {
    std::error_code ec;
    fs::create_directories(outPath.parent_path(), ec);
    if (ec) {
        errOut = "cannot create " + outPath.parent_path().string() + ": " + ec.message();
        return false;
    }

    std::ofstream file(outPath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        errOut = "cannot open for write: " + outPath.string();
        return false;
    }

    if (mz_zip_reader_entry_open(reader) != MZ_OK) {
        errOut = "zip entry_open failed: " + outPath.filename().string();
        return false;
    }

    std::vector<char> buf(64 * 1024);
    written = 0;
    // Jusqu'au bout, quoi qu'annonce l'archive : c'est la fin de la lecture qui permet de contrôler la somme.
    for (int32_t got; (got = mz_zip_reader_entry_read(reader, buf.data(), static_cast<int32_t>(buf.size()))) != 0;) {
        if (got > 0 && (written += got) <= most && file.write(buf.data(), got)) continue;
        mz_zip_reader_entry_close(reader);
        errOut = (got < 0 ? "zip entry_read failed for " : written > most ? "larger than allowed: " : "cannot write ") + outPath.filename().string();
        return false;
    }
    const bool damaged = mz_zip_reader_entry_close(reader) == MZ_CRC_ERROR || written != entrySize;
    file.close();                   // les derniers octets partent ici : un disque plein se voit là
    if (damaged) errOut = "the archive is damaged: " + outPath.filename().string();
    else if (!file) errOut = "cannot write " + outPath.filename().string();
    return !damaged && file;
}

} // anonymous

bool ZipExtractor::extract(const fs::path& zipPath,
                           const fs::path& destDir,
                           const Options& opts,
                           std::string& errorMessage) {
    errorMessage.clear();

    std::error_code ec;
    if (!fs::exists(zipPath, ec)) {
        errorMessage = "zip not found: " + zipPath.string();
        return false;
    }

    if (fs::exists(destDir, ec)) {
        if (!fs::is_directory(destDir, ec)) {
            errorMessage = "destination exists and is not a directory: " + destDir.string();
            return false;
        }
        if (!opts.overwriteExisting && !fs::is_empty(destDir, ec)) {
            errorMessage = "destination is not empty: " + destDir.string();
            return false;
        }
    } else {
        fs::create_directories(destDir, ec);
        if (ec) {
            errorMessage = "cannot create destination: " + ec.message();
            return false;
        }
    }

    void* reader = mz_zip_reader_create();
    if (!reader) {
        errorMessage = "mz_zip_reader_create failed";
        return false;
    }

    const std::unique_ptr<void, void (*)(void*)> kept(reader, [](void* one) {
        mz_zip_reader_close(one);
        mz_zip_reader_delete(&one);
    });

    try {
        int32_t err = mz_zip_reader_open_file(reader, zipPath.string().c_str());
        if (err != MZ_OK) {
            errorMessage = "not a valid zip: " + zipPath.string();
            return false;
        }

        // First pass: walk every entry and validate names + sizes. We don't
        // write anything yet — if any entry is unsafe we refuse up front.
        int64_t totalUncompressed = 0;
        err = mz_zip_reader_goto_first_entry(reader);
        while (err == MZ_OK) {
            mz_zip_file* info = nullptr;
            if (mz_zip_reader_entry_get_info(reader, &info) != MZ_OK || !info) {
                errorMessage = "cannot read entry info";
                return false;
            }

            const std::string rawName = entryName(*info);
            if (sanitizeEntryName(rawName, opts).empty()) {
                errorMessage = "unsafe entry name: \"" + rawName + "\"";
                return false;
            }

            if (info->uncompressed_size > opts.maxEntryUncompressedSize) {
                std::ostringstream oss;
                oss << "entry too large (" << info->uncompressed_size << " bytes > "
                    << opts.maxEntryUncompressedSize << "): " << rawName;
                errorMessage = oss.str();
                return false;
            }

            totalUncompressed += info->uncompressed_size;
            if (totalUncompressed > opts.maxUncompressedSize) {
                std::ostringstream oss;
                oss << "total uncompressed size exceeds " << opts.maxUncompressedSize
                    << " bytes (zip bomb guard)";
                errorMessage = oss.str();
                return false;
            }

            err = mz_zip_reader_goto_next_entry(reader);
        }
        if (err != MZ_END_OF_LIST) {
            errorMessage = "zip walk failed";
            return false;
        }

        // Second pass: actually extract. Names are known safe. Les tailles annoncées peuvent mentir : `done` compte les vraies.
        int64_t done = 0;
        err = mz_zip_reader_goto_first_entry(reader);
        while (err == MZ_OK) {
            mz_zip_file* info = nullptr;
            err = mz_zip_reader_entry_get_info(reader, &info);
            if (err != MZ_OK || !info) break;

            const fs::path out = destDir / sanitizeEntryName(entryName(*info), opts);
            if (mz_zip_reader_entry_is_dir(reader) == MZ_OK) {
                fs::create_directories(out, ec);
                err = mz_zip_reader_goto_next_entry(reader);
                continue;
            }

            int64_t written = 0;
            const int64_t most = std::min(opts.maxEntryUncompressedSize, opts.maxUncompressedSize - done);
            if (!writeEntryContents(reader, out, info->uncompressed_size, most, written, errorMessage)) return false;
            done += written;

            err = mz_zip_reader_goto_next_entry(reader);
        }
        if (err != MZ_END_OF_LIST) errorMessage = "the archive is damaged";
        return err == MZ_END_OF_LIST;
    } catch (const std::exception& e) {         // un nom que ce système ne sait pas écrire
        errorMessage = e.what();
        return false;
    }
}

} // namespace bbfx
