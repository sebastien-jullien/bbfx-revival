#include "VideoImport.h"
#include "../core/Language.h"
#include "VideoEncoder.h"
#include "../core/ChildProcess.h"
#include "../core/UserPaths.h"
#include "../video/TheoraWriter.h"
#include "../studio/ToastSystem.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <csignal>
#  include <fcntl.h>
#  include <sys/wait.h>
#  include <unistd.h>
#endif

namespace bbfx {

namespace fs = std::filesystem;

VideoImport& VideoImport::instance() {
    static VideoImport import;
    return import;
}

VideoImport::~VideoImport() {
    if (mJob) mJob->stop = true;            // la conversion s'arrête et retire ce qu'elle avait commencé
}

std::string VideoImport::folder() { return UserPaths::documentsDir("videos").generic_string(); }

static std::string extensionOf(const std::string& path) {
    auto extension = fs::path(path).extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return extension;
}

bool VideoImport::isReady(const std::string& path) {
    const auto extension = extensionOf(path);
    if (fs::path(path).stem().extension() == ".part") return false;      // en cours de conversion
    if (extension == ".ogv") return true;
    if (extension != ".ogg") return false;
    std::ifstream file(path, std::ios::binary);
    std::string start(4096, '\0');
    file.read(start.data(), static_cast<std::streamsize>(start.size()));
    return start.find("\x80theora") != std::string::npos;
}

bool VideoImport::isForeign(const std::string& path) {
    static const std::vector<std::string> known = {".mp4", ".mov", ".webm", ".m4v", ".mkv", ".avi", ".mpg", ".mpeg", ".wmv", ".gif"};
    return std::find(known.begin(), known.end(), extensionOf(path)) != known.end();
}

std::vector<std::string> VideoImport::list() {
    std::vector<std::string> videos;
    std::error_code ec;
    for (const std::string& dir : {std::string("resources/pack/video"), folder()})
        for (const auto& entry : fs::directory_iterator(dir, ec))
            if (const auto path = entry.path().generic_string(); isReady(path)) videos.push_back(path);
    std::sort(videos.begin(), videos.end());
    return videos;
}

std::string VideoImport::getCurrent() const { return mJob ? fs::path(mJob->source).filename().string() : std::string(); }

void VideoImport::add(const std::string& path, Ready ready) {
    if (VideoEncoder::findFFmpeg().empty())
#ifdef _WIN32
        throw std::runtime_error(tr("BBFx needs ffmpeg, a free program, to read this video. Open PowerShell, type winget install ffmpeg, start BBFx again, then drop the video."));
#else
        throw std::runtime_error(tr("BBFx plays Ogg Theora videos. To convert the others it needs ffmpeg, a free program that is not installed on this PC: install the ffmpeg package of your system, then drop the video again."));
#endif
    auto job = std::make_unique<Job>();
    job->source = path;
    job->ready = std::move(ready);
    mWaiting.push_back(std::move(job));
    next();
}

void VideoImport::next() {
    if (mJob || mWaiting.empty()) return;
    mJob = std::move(mWaiting.front());
    mWaiting.erase(mWaiting.begin());
    // Un nom libre : une vidéo du même nom déjà en bibliothèque reste là.
    const auto name = fs::path(mJob->source).stem().string();
    std::error_code ec;
    for (int n = 1;; ++n) {
        const auto base = folder() + "/" + name + (n == 1 ? "" : " " + std::to_string(n));
        mJob->video = base + ".ogv";
        mJob->sound = base + ".ogg";
        if (!fs::exists(mJob->video, ec) && !fs::exists(mJob->sound, ec)) break;
    }
    mJob->done = std::async(std::launch::async, [job = mJob.get()] { return convert(*job); });
}

void VideoImport::update() {
    if (!mJob || mJob->done.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    const auto job = std::move(mJob);
    const auto name = fs::path(job->source).filename().string();
    if (const auto why = job->done.get(); !why.empty()) {
        std::cerr << "[Video] " << name << " cannot be converted: " << why << std::endl;
        ToastSystem::instance().toast(trWith("{} cannot be converted: {}", name, why), ToastSeverity::Error, 10.0f);
    } else {
        std::error_code ec;
        const bool sound = fs::exists(job->sound, ec);
        ToastSystem::instance().toast(sound
                ? trWith("{} is ready, in the Videos of the Asset Browser. Its sound is beside it: {}", name, fs::path(job->sound).filename().string())
                : trWith("{} is ready, in the Videos of the Asset Browser.", name),
                                      ToastSeverity::Info, 8.0f);
        if (job->ready) job->ready(job->video);
    }
    next();
}

/// Reçoit ce que le programme écrit ; rend faux pour l'arrêter.
using Feed = std::function<bool(const std::uint8_t*, std::size_t)>;

/// Lance un programme sans fenêtre, ses messages dans `log`, et attend sa fin en appelant `watch`, qui rend faux
/// pour l'arrêter. Ce qu'il écrit va à `feed`, ou dans `log` s'il n'y en a pas. Rend le code de fin, −1 s'il n'a
/// pas démarré ou a été arrêté.
static int runQuietly(std::vector<std::string> args, const std::string& log, const std::function<bool()>& watch, const Feed& feed = {}) {
    std::vector<std::uint8_t> block(feed ? 1u << 20 : 0u);
    bool stopped = false;
#ifdef _WIN32
    std::string line;
    for (const auto& arg : args) line += (line.empty() ? "\"" : " \"") + arg + "\"";
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
    const HANDLE out = CreateFileA(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE from = nullptr, to = nullptr;
    if (feed) {
        if (!CreatePipe(&from, &to, &inherit, 1u << 20)) { CloseHandle(out); return -1; }
        SetHandleInformation(from, HANDLE_FLAG_INHERIT, 0);
    }
    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = feed ? to : out;
    startup.hStdError = out;
    HANDLE process = nullptr;
    const HANDLE job = startTogether(line.data(), BELOW_NORMAL_PRIORITY_CLASS, startup, process);
    if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
    if (to) CloseHandle(to);
    if (!job) { if (from) CloseHandle(from); return -1; }
    const auto stop = [&] { stopTogether(job); stopped = true; };
    DWORD size = 0;
    while (from && ReadFile(from, block.data(), static_cast<DWORD>(block.size()), &size, nullptr))
        if (!stopped && (!watch() || !feed(block.data(), size))) stop();
    if (from) CloseHandle(from);
    while (WaitForSingleObject(process, 100) == WAIT_TIMEOUT)
        if (!stopped && !watch()) stop();
    DWORD code = 1;
    GetExitCodeProcess(process, &code);
    CloseHandle(process);
    CloseHandle(job);
    return stopped ? -1 : static_cast<int>(code);
#else
    int way[2] = {-1, -1};
    if (feed && pipe(way) != 0) return -1;
    const pid_t child = fork();
    if (child == 0) {
        if (const int out = ::open(log.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644); out >= 0) { dup2(feed ? way[1] : out, STDOUT_FILENO); dup2(out, STDERR_FILENO); }
        if (feed) { ::close(way[0]); ::close(way[1]); }
        std::vector<char*> argv;
        for (auto& arg : args) argv.push_back(arg.data());
        argv.push_back(nullptr);
        settleChild(false, true);
        execv(argv[0], argv.data());
        _exit(127);
    }
    if (feed) ::close(way[1]);
    if (child < 0) { if (feed) ::close(way[0]); return -1; }
    const auto stop = [&] { ::kill(child, SIGKILL); stopped = true; };
    if (feed) {
        for (ssize_t size; (size = ::read(way[0], block.data(), block.size())) > 0;)
            if (!stopped && (!watch() || !feed(block.data(), static_cast<std::size_t>(size)))) stop();
        ::close(way[0]);
    }
    int status = 0;
    while (waitpid(child, &status, WNOHANG) == 0) {
        if (!stopped && !watch()) stop();
        usleep(100000);
    }
    return stopped ? -1 : WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
}

/// Range en Theora les images que ffmpeg envoie (YUV4MPEG2) : une ligne qui dit la taille et la cadence, puis
/// pour chaque image une ligne et ses trois plans.
class PictureStream {
public:
    explicit PictureStream(std::string path) : mPath(std::move(path)) {}

    bool feed(const std::uint8_t* data, std::size_t size) {
        try {
            mBytes.insert(mBytes.end(), data, data + size);
            std::size_t at = 0;
            while (true) {
                const auto end = std::find(mBytes.begin() + static_cast<std::ptrdiff_t>(at), mBytes.end(), '\n');
                if (end == mBytes.end()) break;
                const auto next = static_cast<std::size_t>(end - mBytes.begin()) + 1;
                if (!mVideo) {
                    open(std::string(mBytes.begin(), end));
                } else {
                    if (mBytes.size() - next < mPicture) break;
                    mVideo->write(mBytes.data() + next);
                    ++mCount;
                }
                at = next + (mCount || mStarted ? mPicture : 0);
                mStarted = true;
            }
            mBytes.erase(mBytes.begin(), mBytes.begin() + static_cast<std::ptrdiff_t>(at));
            return true;
        } catch (const std::exception& e) {
            mWhy = e.what();
            return false;
        }
    }
    void finish() {
        if (!mCount) throw std::runtime_error(tr("no picture in this file"));
        mVideo->finish();
        mVideo.reset();
    }
    double seconds() const { return mCount * mSecond; }
    const std::string& why() const { return mWhy; }

private:
    void open(const std::string& line) {
        TheoraWriter::Shape shape;
        std::istringstream words(line);
        for (std::string word; words >> word;) {
            if (word[0] == 'W') shape.width = std::atoi(word.c_str() + 1);
            if (word[0] == 'H') shape.height = std::atoi(word.c_str() + 1);
            if (word[0] == 'F') std::sscanf(word.c_str(), "F%d:%d", &shape.rateTop, &shape.rateBottom);
        }
        if (line.rfind("YUV4MPEG2 ", 0) != 0 || shape.width <= 0 || shape.height <= 0 || shape.rateTop <= 0 || shape.rateBottom <= 0)
            throw std::runtime_error(tr("ffmpeg gives no picture"));
        mPicture = static_cast<std::size_t>(shape.width) * shape.height + static_cast<std::size_t>((shape.width + 1) / 2) * ((shape.height + 1) / 2) * 2;
        mSecond = static_cast<double>(shape.rateBottom) / shape.rateTop;
        mVideo = std::make_unique<TheoraWriter>(mPath, shape);
    }

    std::string mPath, mWhy;
    std::vector<std::uint8_t> mBytes;
    std::unique_ptr<TheoraWriter> mVideo;
    std::size_t mPicture = 0;
    double mSecond = 0.0;
    int mCount = 0;
    bool mStarted = false;          // la ligne de départ est lue
};

static std::string readAll(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

static double secondsAfter(const std::string& text, std::size_t at) {
    int hours = 0, minutes = 0;
    double seconds = 0.0;
    return std::sscanf(text.c_str() + at, "%d:%d:%lf", &hours, &minutes, &seconds) == 3 ? hours * 3600.0 + minutes * 60.0 + seconds : 0.0;
}

std::string VideoImport::convert(Job& job) {
    const auto program = VideoEncoder::findFFmpeg();
    const auto log = job.video + ".log";
    const auto picture = job.video + ".part.ogv", sound = job.sound + ".part.ogg";
    std::error_code ec;
    double duration = 0.0;
    auto stream = std::make_unique<PictureStream>(picture);
    const auto watch = [&] {
        if (duration <= 0.0) {
            const auto text = readAll(log);
            if (const auto at = text.find("Duration: "); at != std::string::npos) duration = secondsAfter(text, at + 10);
        } else if (stream) {
            job.progress = static_cast<float>(std::clamp(stream->seconds() / duration, 0.0, 1.0));
        }
        return !job.stop.load();
    };
    // ffmpeg lit la vidéo, TheoraWriter l'écrit. 1080p et 60 images par seconde au plus (une capture de navigateur en annonce mille), points carrés ; couleurs que lit BBFx.
    int code = runQuietly({program, "-hide_banner", "-nostdin", "-nostats", "-i", job.source, "-map", "0:v:0", "-an",
        "-vf", "scale=w='max(2,trunc(iw*if(sar,sar,1)*min(1,min(1920/(iw*if(sar,sar,1)),1080/ih))/2)*2)'"
               ":h='max(2,trunc(ih*min(1,min(1920/(iw*if(sar,sar,1)),1080/ih))/2)*2)':out_color_matrix=bt601:out_range=tv,setsar=1,format=yuv420p",
        "-fpsmax", "60", "-pix_fmt", "yuv420p", "-f", "yuv4mpegpipe", "-"}, log, watch, [&](const std::uint8_t* data, std::size_t size) { return stream->feed(data, size); });
    std::string why = stream->why();
    if (code == 0 && why.empty()) {
        try { stream->finish(); } catch (const std::exception& e) { why = e.what(); }
    }
    stream.reset();             // le fichier est refermé avant d'être renommé ou retiré
    if (code != 0 && why.empty()) {
        const auto said = readAll(log);
        std::istringstream lines(said);
        for (std::string line; std::getline(lines, line);)
            if (!line.empty()) why = line;
        if (said.find("matches no streams") != std::string::npos) why = tr("no picture in this file");
        if (job.stop) why = "stopped";
        else if (why.empty()) why = tr("ffmpeg did not start");      // ses codes d'erreur sont négatifs aussi
    } else if (why.empty()) {
        // Le son : son absence n'est pas une erreur.
        code = runQuietly({program, "-y", "-hide_banner", "-nostdin", "-nostats", "-i", job.source, "-map", "0:a:0", "-vn", "-c:a", "libvorbis", "-q:a", "7", sound}, log, watch);
        if (code == 0) fs::rename(sound, job.sound, ec);
        fs::rename(picture, job.video, ec);
        if (ec) why = ec.message();
        job.progress = 1.0f;
    }
    fs::remove(picture, ec);
    fs::remove(sound, ec);
    fs::remove(log, ec);
    return why;
}

} // namespace bbfx
