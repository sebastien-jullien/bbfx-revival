#include "PointCloud.h"
#include "../../core/Language.h"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace bbfx {

namespace {

constexpr std::size_t kLongestLine = 64 * 1024;
constexpr long long kMostPoints = 2'000'000'000;

/// Une sorte de nombre d'un fichier PLY.
struct Kind { std::string_view name, other; int bytes; char family; };       // i : entier signé, u : positif, f : à virgule
constexpr std::array<Kind, 8> kKinds = {{{"char", "int8", 1, 'i'}, {"uchar", "uint8", 1, 'u'}, {"short", "int16", 2, 'i'}, {"ushort", "uint16", 2, 'u'},
                                         {"int", "int32", 4, 'i'}, {"uint", "uint32", 4, 'u'}, {"float", "float32", 4, 'f'}, {"double", "float64", 8, 'f'}}};

struct Property { std::string name; const Kind* kind = nullptr; const Kind* counted = nullptr; };   // `counted` : une liste, et la sorte de son compte
struct Element { std::string name; long long count = 0; std::vector<Property> properties; };

/// Le fichier, lu d'un bout à l'autre par morceaux.
class Reader {
public:
    explicit Reader(const std::filesystem::path& path) : mFile(path, std::ios::binary), mBuffer(1 << 20) {}
    bool isOpen() const { return mFile.is_open(); }
    /// Un morceau du fichier, valable jusqu'à la lecture suivante. Nul s'il n'en reste pas autant.
    const char* take(std::size_t bytes) {
        if (mEnd - mAt < bytes) refill(bytes);
        if (mEnd - mAt < bytes) return nullptr;
        const char* from = mBuffer.data() + mAt;
        mAt += bytes;
        return from;
    }
    bool skip(unsigned long long bytes) {
        while (bytes) {
            const auto part = static_cast<std::size_t>(std::min<unsigned long long>(bytes, 1 << 19));
            if (!take(part)) return false;
            bytes -= part;
        }
        return true;
    }
    /// Une ligne sans sa fin ; rien à la fin du fichier ou si elle n'en finit pas.
    bool line(std::string_view& into) {
        for (std::size_t seen = 0;;) {
            if (const void* found = std::memchr(mBuffer.data() + mAt + seen, '\n', mEnd - mAt - seen)) {
                const std::size_t length = static_cast<const char*>(found) - (mBuffer.data() + mAt);
                into = {mBuffer.data() + mAt, length};
                mAt += length + 1;
                break;
            }
            seen = mEnd - mAt;
            if (seen > kLongestLine) return false;
            refill(seen + 1);
            if (mEnd - mAt == seen) {           // la dernière ligne n'a pas de retour
                into = {mBuffer.data() + mAt, seen};
                mAt = mEnd;
                if (!seen) return false;
                break;
            }
        }
        if (!into.empty() && into.back() == '\r') into.remove_suffix(1);
        return true;
    }

private:
    void refill(std::size_t bytes) {
        std::memmove(mBuffer.data(), mBuffer.data() + mAt, mEnd - mAt);
        mEnd -= mAt;
        mAt = 0;
        if (mBuffer.size() < bytes) mBuffer.resize(bytes);
        mFile.read(mBuffer.data() + mEnd, static_cast<std::streamsize>(mBuffer.size() - mEnd));
        mEnd += static_cast<std::size_t>(mFile.gcount());
    }

    std::ifstream mFile;
    std::vector<char> mBuffer;
    std::size_t mAt = 0, mEnd = 0;
};

double number(const char* from, const Kind& kind, bool turned) {
    std::array<char, 8> bytes{};
    std::memcpy(bytes.data(), from, static_cast<std::size_t>(kind.bytes));
    if (turned) std::reverse(bytes.begin(), bytes.begin() + kind.bytes);
    const auto as = [&]<typename T>(T value) { std::memcpy(&value, bytes.data(), sizeof(T)); return static_cast<double>(value); };
    switch (kind.bytes) {
        case 1: return kind.family == 'i' ? as(std::int8_t{}) : as(std::uint8_t{});
        case 2: return kind.family == 'i' ? as(std::int16_t{}) : as(std::uint16_t{});
        case 4: return kind.family == 'f' ? as(float{}) : kind.family == 'i' ? as(std::int32_t{}) : as(std::uint32_t{});
        default: return as(double{});
    }
}

/// Le mot suivant d'une ligne.
std::string_view word(std::string_view& line) {
    const auto from = line.find_first_not_of(" \t");
    if (from == std::string_view::npos) return line = {};
    const auto to = std::min(line.find_first_of(" \t", from), line.size());
    const auto found = line.substr(from, to - from);
    line.remove_prefix(to);
    return found;
}

/// Hasard stable, de 0 à 1.
float chance(std::uint32_t i, std::uint32_t salt) {
    std::uint32_t h = i * 747796405u + salt * 2891336453u;
    h = ((h >> ((h >> 28) + 4u)) ^ h) * 277803737u;
    return static_cast<float>((h >> 22) ^ h) / 4294967295.0f;
}

class Cloud {
public:
    Cloud(const std::string& file, int count) : mName(std::filesystem::path(file).filename().string()), mReader(file), mWanted(count) {}

    ShapePoints read() {
        if (!mReader.isOpen()) throw std::runtime_error(trWith("the point cloud \"{}\" is not there", mName));
        readHeader();
        for (const auto& element : mElements) {
            if (element.name == "vertex") {
                readPoints(element);
                return arrange();
            }
            pass(element);
        }
        wrong();
    }

private:
    [[noreturn]] void wrong() const { throw std::runtime_error(trWith("\"{}\" is not a point cloud BBFx can read: only PLY files", mName)); }
    [[noreturn]] void cut() const { throw std::runtime_error(trWith("the point cloud \"{}\" is cut short", mName)); }

    void readHeader() {
        const auto kindOf = [this](std::string_view name) {
            const auto found = std::ranges::find_if(kKinds, [&](const Kind& kind) { return kind.name == name || kind.other == name; });
            if (found == kKinds.end()) wrong();
            return &*found;
        };
        std::string_view line;
        if (!mReader.line(line) || line != "ply") wrong();
        for (int lines = 0;; ++lines) {
            if (lines > 1000 || !mReader.line(line)) wrong();
            if (line == "end_header") break;
            const auto what = word(line);
            if (what == "format") {
                const auto how = word(line);
                if (how != "ascii" && how != "binary_little_endian" && how != "binary_big_endian") wrong();
                mText = how == "ascii";
                mTurned = !mText && (how == "binary_big_endian") == (std::endian::native == std::endian::little);
                mKnown = true;
            } else if (what == "element") {
                Element element{std::string(word(line))};
                const auto count = word(line);
                if (std::from_chars(count.data(), count.data() + count.size(), element.count).ec != std::errc{} || element.count < 0 || element.count > kMostPoints) wrong();
                mElements.push_back(std::move(element));
            } else if (what == "property") {
                if (mElements.empty() || mElements.back().properties.size() > 256) wrong();
                Property property;
                auto kind = word(line);
                if (kind == "list") {
                    property.counted = kindOf(word(line));
                    kind = word(line);
                }
                property.kind = kindOf(kind);
                property.name = word(line);
                mElements.back().properties.push_back(std::move(property));
            }
        }
        if (!mKnown) wrong();
    }

    /// Passe ce qui est rangé avant les points.
    void pass(const Element& element) {
        std::string_view line;
        if (mText) {
            for (long long i = 0; i < element.count; ++i) if (!mReader.line(line)) cut();
            return;
        }
        if (std::ranges::none_of(element.properties, [](const auto& one) { return one.counted; })) {
            unsigned long long stride = 0;
            for (const auto& one : element.properties) stride += static_cast<unsigned>(one.kind->bytes);
            if (!mReader.skip(stride * static_cast<unsigned long long>(element.count))) cut();
            return;
        }
        for (long long i = 0; i < element.count; ++i)
            for (const auto& one : element.properties) {
                double many = 1.0;
                if (one.counted) {
                    const char* from = mReader.take(static_cast<std::size_t>(one.counted->bytes));
                    if (!from) cut();
                    many = number(from, *one.counted, mTurned);
                }
                if (many < 0.0 || many > 1e9 || !mReader.skip(static_cast<unsigned long long>(many) * static_cast<unsigned>(one.kind->bytes))) cut();
            }
    }

    void readPoints(const Element& element) {
        // Où sont les trois places et les trois couleurs, parmi les nombres d'un point.
        std::array<int, 6> place;
        place.fill(-1);
        static constexpr std::array<std::array<std::string_view, 3>, 6> kNames = {{{"x", "", ""}, {"y", "", ""}, {"z", "", ""}, {"red", "r", "diffuse_red"}, {"green", "g", "diffuse_green"}, {"blue", "b", "diffuse_blue"}}};
        std::vector<int> from;
        int stride = 0, grey = -1;
        for (int i = 0; i < static_cast<int>(element.properties.size()); ++i) {
            const auto& one = element.properties[i];
            if (one.counted) wrong();
            from.push_back(stride);
            stride += one.kind->bytes;
            for (std::size_t k = 0; k < kNames.size(); ++k) if (std::ranges::find(kNames[k], one.name) != kNames[k].end()) place[k] = i;
            if (one.name == "intensity" || one.name == "scalar_intensity" || one.name == "scalar_Intensity") grey = i;
        }
        if (place[0] < 0 || place[1] < 0 || place[2] < 0) wrong();
        if (!element.count) throw std::runtime_error(trWith("the point cloud \"{}\" is empty", mName));
        const bool coloured = place[3] >= 0 && place[4] >= 0 && place[5] >= 0;
        if (!coloured && grey >= 0) place[3] = place[4] = place[5] = grey;
        const auto whole = [&](int i) {         // un nombre entier va de 0 à son plus grand ; un autre, de 0 à 1
            const auto* kind = element.properties[i].kind;
            return kind->family == 'f' ? 1.0 : kind->bytes == 1 ? 255.0 : kind->bytes == 2 ? 65535.0 : 4294967295.0;
        };

        const long long kept = std::min<long long>(element.count, mWanted);
        mPoints.reserve(static_cast<std::size_t>(kept));
        std::vector<double> values(element.properties.size());
        std::string_view line;
        long long done = 0;
        for (long long i = 0; i < kept; ++i) {
            // Le point pris dans la i-ième part égale du fichier : jamais le même rang dans chacune, pour ne pas dessiner de trame.
            const double part = static_cast<double>(element.count) / static_cast<double>(kept);
            const auto wanted = std::clamp(static_cast<long long>((static_cast<double>(i) + chance(static_cast<std::uint32_t>(i), 1)) * part), done, element.count - 1);
            if (mText) {
                for (; done <= wanted; ++done) if (!mReader.line(line)) cut();
                for (auto& value : values) {
                    const auto text = word(line);
                    if (std::from_chars(text.data(), text.data() + text.size(), value).ec != std::errc{}) wrong();
                }
            } else {
                if (!mReader.skip(static_cast<unsigned long long>(wanted - done) * static_cast<unsigned>(stride))) cut();
                const char* bytes = mReader.take(static_cast<std::size_t>(stride));
                if (!bytes) cut();
                done = wanted + 1;
                for (std::size_t k = 0; k < place.size(); ++k)
                    if (place[k] >= 0) values[place[k]] = number(bytes + from[place[k]], *element.properties[place[k]].kind, mTurned);
            }
            ShapePoint point;
            const std::array<double, 3> at = {values[place[0]], values[place[1]], values[place[2]]};
            if (!std::ranges::all_of(at, [](double v) { return std::isfinite(v); })) continue;
            // Un relevé peut être placé sur la carte du monde : ses grands nombres se comptent depuis son premier point.
            if (mPoints.empty()) mFrom = at;
            point.at = Ogre::Vector3(static_cast<float>(at[0] - mFrom[0]), static_cast<float>(at[1] - mFrom[1]), static_cast<float>(at[2] - mFrom[2]));
            point.up = Ogre::Vector3::ZERO;             // un relevé a déjà son épaisseur
            if (coloured)
                for (int k = 0; k < 3; ++k) {
                    const double value = values[place[3 + k]] / whole(place[3 + k]);
                    point.color[k] = std::isfinite(value) ? static_cast<float>(std::clamp(value, 0.0, 1.0)) : 0.0f;
                }
            else if (grey >= 0) mGreys.push_back(values[grey]);
            mPoints.push_back(point);
        }
        if (mPoints.empty()) throw std::runtime_error(trWith("the point cloud \"{}\" is empty", mName));
        if (!coloured && grey >= 0) stretch();
    }

    /// Les mesures d'un scanneur n'ont pas d'échelle convenue : du plus sombre au plus clair. Un point sans retour est noir.
    void stretch() {
        double low = std::numeric_limits<double>::infinity(), high = -low;
        for (const double grey : mGreys)
            if (std::isfinite(grey)) { low = std::min(low, grey); high = std::max(high, grey); }
        for (std::size_t i = 0; i < mPoints.size(); ++i) {
            const float light = !(high > low) ? 1.0f : !std::isfinite(mGreys[i]) ? 0.0f : static_cast<float>((mGreys[i] - low) / (high - low));
            mPoints[i].color.r = mPoints[i].color.g = mPoints[i].color.b = light;
        }
        mGreys = {};
    }

    /// Centre le relevé, le ramène à une taille de 1 et donne un point à chaque grain.
    ShapePoints arrange() {
        const std::size_t many = mPoints.size();
        Ogre::Vector3 low, high;
        std::vector<float> sorted(many);
        for (int axis = 0; axis < 3; ++axis) {
            for (std::size_t i = 0; i < many; ++i) sorted[i] = mPoints[i].at[axis];
            const auto pick = [&](double part) {
                const auto nth = sorted.begin() + static_cast<std::ptrdiff_t>(part * static_cast<double>(many - 1));
                std::nth_element(sorted.begin(), nth, sorted.end());
                return *nth;
            };
            low[axis] = pick(0.005);
            high[axis] = pick(0.995);
        }
        const auto size = high - low, centre = (low + high) * 0.5f;
        const float largest = std::max({size.x, size.y, size.z}), scale = largest > 1e-9f ? 1.0f / largest : 1.0f;
        for (auto& p : mPoints) p.at = (p.at - centre) * scale;
        std::erase_if(mPoints, [](const auto& p) { return p.at.length() > 3.0f; });     // un reflet mesuré à l'autre bout de la ville
        if (mPoints.empty()) throw std::runtime_error(trWith("the point cloud \"{}\" is empty", mName));

        // Les points d'un fichier se suivent dans l'espace ; les grains, non : un grain sur dix montre encore tout le relevé.
        const auto kept = static_cast<std::uint64_t>(mPoints.size());
        std::uint64_t step = 7368787;
        while (std::gcd(step, kept) != 1) ++step;
        const float loose = 0.5f / std::sqrt(static_cast<float>(kept));
        ShapePoints points(static_cast<std::size_t>(mWanted));
        for (std::uint32_t i = 0; i < points.size(); ++i) {
            points[i] = mPoints[static_cast<std::size_t>(i * step % kept)];
            if (i >= kept) points[i].at += (Ogre::Vector3(chance(i, 2), chance(i, 3), chance(i, 4)) - 0.5f) * loose;     // plus de grains que de points
        }
        return points;
    }

    const std::string mName;
    Reader mReader;
    const int mWanted;
    std::vector<Element> mElements;
    bool mText = false, mTurned = false, mKnown = false;
    std::array<double, 3> mFrom{};
    ShapePoints mPoints;
    std::vector<double> mGreys;         // intensités telles qu'écrites, une par point
};

} // namespace

ShapeRecipe shapeOfCloud(const std::string& file, int count) {
    return [file, count] { return Cloud(file, count).read(); };
}

} // namespace bbfx
