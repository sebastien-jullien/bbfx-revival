#include "CameraHooks.h"
#include "StudioApp.h"
#include "nodes/LiveCameraNode.h"
#include "../core/Animator.h"
#include "../core/Gl.h"
#include "../core/KeptGlState.h"
#include "../core/UserPaths.h"
#include "../network/HttpClient.h"
#include "../video/Cameras.h"

#include <OgreTextureManager.h>
#include <SDL3/SDL_timer.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>

namespace bbfx {

namespace {

// ── La caméra d'essai : une pièce fixe, le grain d'un capteur, et quelqu'un à une place connue ──

struct Person { bool here = false; float x = 0.5f, y = 0.5f, size = 1.0f; };

/// Ce que l'essai décide, lu par les fils des caméras.
struct Trial {
    std::mutex mutex;
    std::vector<CameraInfo> known;
    std::vector<std::string> unplugged;
    std::string refusal;                ///< cause donnée par une caméra qui refuse de s'ouvrir
    Person person;
    float light = 1.0f, slow = 0.0f;    ///< éclairage de la pièce ; secondes pour s'ouvrir
    bool backdrop = false;              ///< un fond vert uni, au lieu de la pièce
    unsigned changes = 0;
    int opened = 0;                     ///< combien de fois une caméra s'est allumée

    bool isPlugged(const std::string& name) const { return std::ranges::find(unplugged, name) == unplugged.end(); }
};

/// Une silhouette debout, en hauteurs d'image : tête, buste, bras et jambes. Vrai si le point en fait partie.
bool isInside(const Person& person, float x, float y, float shape) {
    if (!person.here) return false;
    const float px = std::abs((x - person.x) * shape) / person.size, py = (person.y - y) / person.size;     // vers le haut
    const auto limb = [&](float ax, float ay, float bx, float by, float r) {
        const float dx = bx - ax, dy = by - ay;
        const float t = std::clamp(((px - ax) * dx + (py - ay) * dy) / std::max(dx * dx + dy * dy, 1e-6f), 0.0f, 1.0f);
        return std::hypot(px - ax - t * dx, py - ay - t * dy) < r;
    };
    return limb(0.0f, 0.31f, 0.0f, 0.30f, 0.075f) || limb(0.0f, 0.15f, 0.0f, -0.05f, 0.09f) || limb(0.08f, 0.16f, 0.22f, 0.02f, 0.035f) || limb(0.045f, -0.05f, 0.08f, -0.38f, 0.045f);
}

class TrialCamera : public CameraDevice {
public:
    TrialCamera(std::shared_ptr<Trial> trial, std::string name, CameraMode mode) : mTrial(std::move(trial)), mName(std::move(name)), mMode(mode), mStart(Cameras::now()) {}
    CameraMode mode() const override { return mMode; }
    bool isLost() const override {
        const std::scoped_lock lock(mTrial->mutex);
        return !mTrial->isPlugged(mName);
    }

    bool next(CameraPicture& into) override {
        const auto due = static_cast<long long>((Cameras::now() - mStart) * mMode.rate);
        if (due <= mSeen) return false;
        mSeen = due;
        Person person;
        float light = 1.0f;
        bool backdrop = false;
        {
            const std::scoped_lock lock(mTrial->mutex);
            if (!mTrial->isPlugged(mName)) return false;
            person = mTrial->person;
            light = mTrial->light;
            backdrop = mTrial->backdrop;
        }
        if (mRoom.empty() || light != mLight || backdrop != mBackdrop) build(light, backdrop);
        into.resize(mMode.width, mMode.height);
        into.wide = into.full = false;
        into.bytes = mRoom;
        const int w = mMode.width, h = mMode.height;
        const float shape = static_cast<float>(w) / static_cast<float>(h);
        if (person.here) {
            const int top = std::max(0, static_cast<int>((person.y - 0.4f * person.size) * h)), bottom = std::min(h, static_cast<int>((person.y + 0.45f * person.size) * h) + 1);
            const int left = std::max(0, static_cast<int>((person.x - 0.27f * person.size / shape) * w)), right = std::min(w, static_cast<int>((person.x + 0.27f * person.size / shape) * w) + 1);
            for (int y = top; y < bottom; ++y)
                for (int x = left; x < right; ++x) {
                    if (!isInside(person, (x + 0.5f) / w, (y + 0.5f) / h, shape)) continue;
                    into.bytes[static_cast<std::size_t>(y) * w + x] = static_cast<std::uint8_t>(16.0f + 219.0f * std::min(1.0f, light * 0.62f));
                    const std::size_t colour = static_cast<std::size_t>(w) * h + static_cast<std::size_t>(y / 2) * w + (x & ~1);
                    into.bytes[colour] = 104;                   // une peau, un tissu clair : ni la pièce ni le fond vert
                    into.bytes[colour + 1] = 158;
                }
        }
        // Le grain d'un capteur, jamais deux fois le même.
        const std::size_t shift = static_cast<std::size_t>(mSeen) * 7919 % mGrain.size();
        std::size_t at = shift;
        for (std::size_t i = 0; i < static_cast<std::size_t>(w) * h; ++i) {
            into.bytes[i] = static_cast<std::uint8_t>(into.bytes[i] + mGrain[at]);
            if (++at == mGrain.size()) at = 0;
        }
        return true;
    }

private:
    void build(float light, bool backdrop) {
        mLight = light;
        mBackdrop = backdrop;
        const int w = mMode.width, h = mMode.height;
        mRoom.assign(static_cast<std::size_t>(w) * h * 3 / 2, 128);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                // Des lattes au mur, un sol plus sombre, une affiche.
                const float u = static_cast<float>(x) / w, v = static_cast<float>(y) / h;
                float level = 0.32f + 0.08f * std::sin(u * 60.0f) + 0.1f * u;
                if (v > 0.8f) level = 0.18f + 0.03f * std::sin(v * 300.0f);
                if (u > 0.08f && u < 0.22f && v > 0.15f && v < 0.45f) level = 0.5f;
                if (backdrop) level = 0.45f;
                mRoom[static_cast<std::size_t>(y) * w + x] = static_cast<std::uint8_t>(16.0f + 219.0f * std::min(1.0f, level * light));
                if (backdrop && !(x & 1) && !(y & 1)) {
                    const std::size_t colour = static_cast<std::size_t>(w) * h + static_cast<std::size_t>(y / 2) * w + x;
                    mRoom[colour] = 75;
                    mRoom[colour + 1] = 62;
                }
            }
        unsigned seed = 12345;
        for (auto& one : mGrain) {
            seed = seed * 1664525u + 1013904223u;
            one = static_cast<std::int8_t>(static_cast<int>(seed >> 24) % 7 - 3);
        }
    }

    std::shared_ptr<Trial> mTrial;
    const std::string mName;
    const CameraMode mMode;
    const double mStart;
    long long mSeen = 0;
    float mLight = -1.0f;
    bool mBackdrop = false;
    std::vector<std::uint8_t> mRoom;
    std::array<std::int8_t, 65537> mGrain{};
};

class TrialCameras : public CameraDriver {
public:
    explicit TrialCameras(std::shared_ptr<Trial> trial) : mTrial(std::move(trial)) {}
    std::vector<CameraInfo> list() override {
        const std::scoped_lock lock(mTrial->mutex);
        auto found = mTrial->known;
        std::erase_if(found, [&](const auto& one) { return !mTrial->isPlugged(one.name); });
        return found;
    }
    std::unique_ptr<CameraDevice> open(const std::string& name, const CameraMode& wanted) override {
        float slow = 0.0f;
        std::string refusal;
        std::vector<CameraMode> modes;
        {
            const std::scoped_lock lock(mTrial->mutex);
            slow = mTrial->slow;
            refusal = mTrial->refusal;
            for (const auto& one : mTrial->known) if (one.name == name && mTrial->isPlugged(name)) modes = one.modes;
        }
        std::this_thread::sleep_for(std::chrono::duration<float>(slow));
        if (modes.empty()) return nullptr;
        if (!refusal.empty()) throw std::runtime_error(refusal);
        const std::scoped_lock lock(mTrial->mutex);
        ++mTrial->opened;
        return std::make_unique<TrialCamera>(mTrial, name, Cameras::nearest(modes, wanted));
    }
    unsigned changes() override {
        const std::scoped_lock lock(mTrial->mutex);
        return mTrial->changes;
    }

private:
    std::shared_ptr<Trial> mTrial;
};

/// Une texture entière, réduite à quelques cases : la moyenne de chacune, en rouge, vert, bleu et opacité de 0 à 1.
std::vector<float> reduced(const std::string& name, int columns, int rows) {
    const auto texture = Ogre::TextureManager::getSingleton().getByName(name, Ogre::RGN_AUTODETECT);
    if (!texture || columns < 1 || rows < 1) return {};
    const int w = static_cast<int>(texture->getWidth()), h = static_cast<int>(texture->getHeight());
    std::vector<float> all(static_cast<std::size_t>(w) * h * 4), out(static_cast<std::size_t>(columns) * rows * 4);
    {
        const KeptGlState kept;
        glBindTexture(GL_TEXTURE_2D, gl::idOf(texture));
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_FLOAT, all.data());
    }
    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column) {
            const int x0 = column * w / columns, x1 = std::max(x0 + 1, (column + 1) * w / columns), y0 = row * h / rows, y1 = std::max(y0 + 1, (row + 1) * h / rows);
            std::array<double, 4> sum{};
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x)
                    for (std::size_t c = 0; c < 4; ++c) sum[c] += all[(static_cast<std::size_t>(y) * w + x) * 4 + c];
            for (std::size_t c = 0; c < 4; ++c)
                out[(static_cast<std::size_t>(row) * columns + column) * 4 + c] = static_cast<float>(sum[c] / (static_cast<double>(x1 - x0) * (y1 - y0)));
        }
    return out;
}

} // namespace

void installCameraHooks(sol::table& dbg, StudioApp* app) {
    static auto trial = std::make_shared<Trial>();
    auto camera = dbg.create_named("camera");

    // Met la caméra d'essai à la place de celles du PC. Rend la main au PC avec `false`.
    camera["pretend"] = [](sol::object wanted) {
        if (wanted.is<bool>() && !wanted.as<bool>()) return Cameras::instance().pretend(nullptr);
        auto fresh = std::make_shared<Trial>();
        fresh->known = {{"Trial Camera", {{1920, 1080, 30.0f}, {1280, 720, 60.0f}, {1280, 720, 30.0f}, {640, 480, 30.0f}, {320, 240, 15.0f}}}, {"Second Camera", {{640, 480, 30.0f}}}};
        if (wanted.get_type() == sol::type::table)
            if (const sol::optional<int> count = wanted.as<sol::table>()["count"]) fresh->known.resize(static_cast<std::size_t>(std::clamp(*count, 0, 2)));
        trial = fresh;
        Cameras::instance().pretend(std::make_shared<TrialCameras>(trial));
    };
    camera["plug"] = [](const std::string& name, bool on) {
        const std::scoped_lock lock(trial->mutex);
        std::erase(trial->unplugged, name);
        if (!on) trial->unplugged.push_back(name);
        ++trial->changes;
    };
    camera["refuse"] = [](sol::optional<std::string> why) {
        const std::scoped_lock lock(trial->mutex);
        trial->refusal = why.value_or("");
    };
    // La pièce : éclairage, fond vert, secondes pour s'ouvrir.
    camera["room"] = [](const sol::table& wanted) {
        const std::scoped_lock lock(trial->mutex);
        trial->light = wanted.get_or("light", trial->light);
        trial->backdrop = wanted.get_or("backdrop", trial->backdrop);
        trial->slow = wanted.get_or("slow", trial->slow);
    };
    // Quelqu'un à cette place, de 0 à 1 depuis le haut à gauche ; personne sans rien.
    camera["person"] = [](sol::optional<float> x, sol::optional<float> y, sol::optional<float> size) {
        const std::scoped_lock lock(trial->mutex);
        trial->person = {x.has_value(), x.value_or(0.5f), y.value_or(0.5f), size.value_or(1.0f)};
    };
    // La part de chaque case que cette personne couvre vraiment, de 0 à 1.
    camera["outline"] = [](int columns, int rows, sol::optional<float> shape) {
        Person person;
        {
            const std::scoped_lock lock(trial->mutex);
            person = trial->person;
        }
        std::vector<float> out;
        constexpr int kFine = 8;
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column) {
                int in = 0;
                for (int i = 0; i < kFine * kFine; ++i)
                    in += isInside(person, (column + (i % kFine + 0.5f) / kFine) / columns, (row + (i / kFine + 0.5f) / kFine) / rows, shape.value_or(16.0f / 9.0f)) ? 1 : 0;
                out.push_back(static_cast<float>(in) / (kFine * kFine));
            }
        return sol::as_table(out);
    };
    camera["opened"] = [] {
        const std::scoped_lock lock(trial->mutex);
        return trial->opened;
    };

    camera["state"] = [app](sol::this_state state) {
        sol::state_view lua(state);
        auto& cameras = Cameras::instance();
        auto names = lua.create_table();
        for (const auto& one : cameras.list()) names.add(one.name);
        auto& consent = app->getCameraConsent();
        return lua.create_table_with("listed", cameras.isListed(), "cameras", names, "allowed", cameras.isAllowed(), "on", cameras.isOn(), "names_on", cameras.namesOn(),
                                     "asking", consent.isAsking(), "wanted", consent.isWanted(), "someone", CameraConsent::isSomeoneShown());
    };
    // Images et vidéos écrites dans les dossiers de BBFx depuis son lancement, hors celles que les essais demandent.
    camera["files_since_start"] = [] {
        static const auto start = std::filesystem::file_time_type::clock::now() - std::chrono::duration_cast<std::filesystem::file_time_type::duration>(std::chrono::duration<double>(SDL_GetTicks() / 1000.0));
        static const std::set<std::string> kPictures = {".png", ".jpg", ".jpeg", ".bmp", ".raw", ".yuv", ".ogg", ".ogv", ".mp4", ".mkv", ".webm", ".nv12"};
        std::vector<std::string> found;
        for (const auto& folder : {UserPaths::settingsDir(), UserPaths::documentsDir()}) {
            std::error_code ec;
            for (auto it = std::filesystem::recursive_directory_iterator(folder, ec); !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec))
                if (std::error_code time; it->is_regular_file(time) && kPictures.contains(it->path().extension().string()) && it->last_write_time(time) > start) found.push_back(it->path().generic_string());
        }
        return sol::as_table(found);
    };
    camera["sent"] = [] { return HttpClient::getRequestCount(); };
    camera["answer"] = [app](bool yes) { app->getCameraConsent().answer(yes); };
    camera["node"] = [](const std::string& name, sol::this_state state) -> sol::object {
        const auto* node = dynamic_cast<const LiveCameraNode*>(Animator::instance()->getRegisteredNode(name));
        if (!node) return sol::lua_nil;
        static constexpr const char* kShowing[] = {"nothing", "film", "camera"};
        sol::state_view lua(state);
        return sol::make_object(lua, lua.create_table_with("showing", kShowing[static_cast<int>(node->getShowing())], "lag", node->getLag(), "send_ms", node->getSendMs()));
    };
    dbg["texture_cells"] = [](const std::string& name, int columns, int rows) { return sol::as_table(reduced(name, columns, rows)); };
}

} // namespace bbfx
