#include "VideoEncoder.h"
#include "../core/Language.h"
#include "../core/ChildProcess.h"
#include "../core/UserPaths.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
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

static constexpr std::size_t kWaiting = 6;      // images en attente : 150 Mo en 4K

std::string VideoEncoder::findFFmpeg() {
#ifdef _WIN32
    const char* const name = "ffmpeg.exe";
    const char separator = ';';
    std::vector<fs::path> places = {"C:/ffmpeg/bin", "C:/Program Files/ffmpeg/bin", "C:/Program Files (x86)/ffmpeg/bin", "C:/ProgramData/chocolatey/bin"};
#else
    const char* const name = "ffmpeg";
    const char separator = ':';
    std::vector<fs::path> places = {"/usr/bin", "/usr/local/bin", "/opt/homebrew/bin"};
#endif
    std::vector<fs::path> folders = {UserPaths::programDir()};
    if (const char* path = std::getenv("PATH")) {
        const std::string all = path;
        for (std::size_t from = 0; from <= all.size();) {
            const auto to = std::min(all.find(separator, from), all.size());
            if (to > from) folders.emplace_back(all.substr(from, to - from));
            from = to + 1;
        }
    }
    folders.insert(folders.end(), places.begin(), places.end());
    std::error_code ec;
    for (const auto& folder : folders)
        if (fs::is_regular_file(folder / name, ec)) return (folder / name).string();
    return {};
}

void VideoEncoder::start(const std::string& target, const Format& format) {
    cancel();
    const std::string program = findFFmpeg();
    if (program.empty()) throw std::runtime_error(tr("ffmpeg is not installed on this PC"));
    mTarget = target;
    mPart = target + ".part.mp4";
    mLog = target + ".log";
    std::vector<std::string> args = {program, "-y", "-hide_banner", "-loglevel", "error",
        "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", std::to_string(format.width) + "x" + std::to_string(format.height),
        "-r", std::to_string(format.fps), "-i", "-"};
    // `aac_pns` remplace le bruit par un bruit de synthèse : sur une frappe forte, il dépasse l'original et le son claque.
    if (!format.sound.empty()) args.insert(args.end(), {"-i", format.sound, "-c:a", "aac", "-aac_pns", "0", "-b:a", "320k"});
    // Couleurs de la vidéo haute définition, annoncées au lecteur : sans cela, il les devine.
    args.insert(args.end(), {"-vf", "scale=out_color_matrix=bt709:out_range=tv", "-colorspace", "bt709", "-color_primaries", "bt709",
        "-color_trc", "bt709", "-color_range", "tv", "-c:v", "libx264", "-preset", "medium", "-crf", "16", "-pix_fmt", "yuv420p",
        "-movflags", "+faststart", mPart});
    mEnd = mBroken = false;
    mQueue.clear();

#ifdef _WIN32
    std::string line;
    for (const auto& arg : args) line += (line.empty() ? "\"" : " \"") + arg + "\"";
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
    HANDLE readEnd = nullptr, writeEnd = nullptr;
    if (!CreatePipe(&readEnd, &writeEnd, &inherit, 1 << 22)) throw std::runtime_error(tr("no pipe to ffmpeg"));
    SetHandleInformation(writeEnd, HANDLE_FLAG_INHERIT, 0);
    HANDLE log = CreateFileA(mLog.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = readEnd;
    startup.hStdOutput = startup.hStdError = log;
    HANDLE process = nullptr;
    const HANDLE job = startTogether(line.data(), BELOW_NORMAL_PRIORITY_CLASS, startup, process);
    CloseHandle(readEnd);
    if (log != INVALID_HANDLE_VALUE) CloseHandle(log);
    if (!job) {
        CloseHandle(writeEnd);
        std::error_code ec;
        fs::remove(mLog, ec);           // vide : rien ne s'est lancé
        throw std::runtime_error(tr("ffmpeg cannot be started"));
    }
    mJob = reinterpret_cast<std::uintptr_t>(job);
    mProcess = reinterpret_cast<std::uintptr_t>(process);
    mPipe = reinterpret_cast<std::uintptr_t>(writeEnd);
#else
    int ends[2];
    if (pipe(ends) != 0) throw std::runtime_error(tr("no pipe to ffmpeg"));
    const pid_t child = fork();
    if (child < 0) { ::close(ends[0]); ::close(ends[1]); throw std::runtime_error(tr("ffmpeg cannot be started")); }
    if (child == 0) {
        dup2(ends[0], STDIN_FILENO);
        ::close(ends[0]); ::close(ends[1]);
        if (const int log = ::open(mLog.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644); log >= 0) { dup2(log, STDOUT_FILENO); dup2(log, STDERR_FILENO); }
        std::vector<char*> argv;
        for (auto& arg : args) argv.push_back(arg.data());
        argv.push_back(nullptr);
        settleChild(true, true);
        execv(argv[0], argv.data());
        _exit(127);
    }
    ::close(ends[0]);
    mProcess = static_cast<std::uintptr_t>(child);
    mPipe = static_cast<std::uintptr_t>(ends[1]);
#endif
    mWriter = std::thread([this] { writeLoop(); });
}

void VideoEncoder::writeLoop() {
    for (;;) {
        std::vector<unsigned char> image;
        {
            std::unique_lock lock(mMutex);
            mChanged.wait(lock, [this] { return mEnd || !mQueue.empty(); });
            if (mQueue.empty()) return;
            image = std::move(mQueue.front());
            mQueue.pop_front();
        }
        mChanged.notify_all();
        std::size_t done = 0;
        while (done < image.size()) {
#ifdef _WIN32
            DWORD written = 0;
            const bool ok = WriteFile(reinterpret_cast<HANDLE>(mPipe), image.data() + done, static_cast<DWORD>(image.size() - done), &written, nullptr) && written > 0;
#else
            const auto written = ::write(static_cast<int>(mPipe), image.data() + done, image.size() - done);
            const bool ok = written > 0;
#endif
            if (!ok) {
                const std::lock_guard lock(mMutex);
                mBroken = true;
                mQueue.clear();
                mChanged.notify_all();
                return;
            }
            done += static_cast<std::size_t>(written);
        }
    }
}

void VideoEncoder::add(std::vector<unsigned char> image) {
    std::unique_lock lock(mMutex);
    mChanged.wait(lock, [this] { return mBroken || mQueue.size() < kWaiting; });
    if (mBroken) {
        lock.unlock();
        throw std::runtime_error(reason());
    }
    mQueue.push_back(std::move(image));
    mChanged.notify_all();
}

int VideoEncoder::closeProcess(bool kill) {
    if (!mProcess) return 0;
    {
        const std::lock_guard lock(mMutex);
        mEnd = true;
        if (kill) mQueue.clear();
    }
    mChanged.notify_all();
    int code = 0;
#ifdef _WIN32
    const HANDLE process = reinterpret_cast<HANDLE>(mProcess);
    const HANDLE job = reinterpret_cast<HANDLE>(mJob);
    if (kill) stopTogether(job);                // débloque l'écriture en cours
    if (mWriter.joinable()) mWriter.join();
    CloseHandle(reinterpret_cast<HANDLE>(mPipe));
    WaitForSingleObject(process, INFINITE);
    DWORD result = 0;
    GetExitCodeProcess(process, &result);
    CloseHandle(process);
    CloseHandle(job);
    mJob = 0;
    code = static_cast<int>(result);
#else
    if (kill) ::kill(static_cast<pid_t>(mProcess), SIGKILL);
    if (mWriter.joinable()) mWriter.join();
    ::close(static_cast<int>(mPipe));
    int status = 0;
    waitpid(static_cast<pid_t>(mProcess), &status, 0);
    code = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
    mProcess = mPipe = 0;
    return code;
}

std::string VideoEncoder::reason() const {
    std::ifstream log(mLog);
    std::string line, last;
    while (std::getline(log, line)) if (!line.empty()) last = line;
    return last.empty() ? tr("ffmpeg stopped") : "ffmpeg: " + last;
}

void VideoEncoder::finish() {
    if (!mProcess) return;
    const int code = closeProcess(false);
    std::error_code ec;
    if (code != 0 || mBroken) {
        const std::string why = reason();
        fs::remove(mPart, ec);
        fs::remove(mLog, ec);
        throw std::runtime_error(why);
    }
    fs::remove(mLog, ec);
    fs::rename(mPart, mTarget, ec);
    if (ec) throw std::runtime_error(trWith("the video is ready but could not be named: {}", mPart));
}

void VideoEncoder::cancel() {
    if (!mProcess) return;
    closeProcess(true);
    std::error_code ec;
    fs::remove(mPart, ec);
    fs::remove(mLog, ec);
}

} // namespace bbfx
