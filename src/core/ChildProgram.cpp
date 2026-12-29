#include "ChildProgram.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string_view>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <csignal>
#  include <fcntl.h>
#  include <poll.h>
#  include <spawn.h>
#  include <sys/prctl.h>
#  include <sys/resource.h>
#  include <sys/wait.h>
#  include <unistd.h>
extern char** environ;
#endif

namespace bbfx {

namespace fs = std::filesystem;
using namespace std::chrono_literals;

static constexpr std::size_t kMessagesKept = 8000;                  // la fin des messages suffit à dire ce qui ne va pas
static constexpr auto kDrain = 2s;                                  // laissé à un tuyau encore tenu par un autre programme

ChildProgram::ChildProgram(Launch launch) : mThread([this, wanted = std::move(launch)]() mutable { work(std::move(wanted)); }) {}

ChildProgram::~ChildProgram() {
    stop();
    mThread.join();
}

std::optional<std::string> ChildProgram::line() {
    std::lock_guard lock(mLock);
    if (mLines.empty()) return std::nullopt;
    auto line = std::move(mLines.front());
    mLines.pop_front();
    return line;
}

bool ChildProgram::over() const {
    if (!mOver) return false;
    std::lock_guard lock(mLock);
    return mLines.empty();
}

std::string ChildProgram::failure() const { std::lock_guard lock(mLock); return mFailure; }
std::string ChildProgram::messages() const { std::lock_guard lock(mLock); return mMessages; }

void ChildProgram::take(const char* data, std::size_t size) {
    std::lock_guard lock(mLock);
    mPartial.append(data, size);
    std::size_t from = 0;
    for (std::size_t end; (end = mPartial.find('\n', from)) != std::string::npos; from = end + 1) {
        std::string one = mPartial.substr(from, end - from);
        if (!one.empty() && one.back() == '\r') one.pop_back();
        mLines.push_back(std::move(one));
    }
    mPartial.erase(0, from);
}

void ChildProgram::takeMessage(const char* data, std::size_t size) {
    std::lock_guard lock(mLock);
    mMessages.append(data, size);
    if (mMessages.size() > kMessagesKept) mMessages.erase(0, mMessages.size() - kMessagesKept);
}

ChildProgram::Result ChildProgram::run(Launch launch, std::chrono::milliseconds patience) {
    ChildProgram child(std::move(launch));
    const auto until = std::chrono::steady_clock::now() + patience;
    Result result;
    while (!child.over()) {
        if (auto one = child.line()) { result.out += *one + '\n'; continue; }
        if (std::chrono::steady_clock::now() > until) result.late = true, child.stop();
        std::this_thread::sleep_for(5ms);
    }
    result.code = child.code();
    result.messages = child.failure().empty() ? child.messages() : child.failure();
    return result;
}

#ifdef _WIN32

namespace {

/// Une ressource du système, refermée toute seule.
class Handle {
public:
    Handle() = default;
    explicit Handle(HANDLE handle) : mHandle(handle) {}
    ~Handle() { close(); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    void close() { if (mHandle && mHandle != INVALID_HANDLE_VALUE) CloseHandle(mHandle); mHandle = nullptr; }
    HANDLE get() const { return mHandle; }
    HANDLE* put() { close(); return &mHandle; }
private:
    HANDLE mHandle = nullptr;
};

std::wstring wide(const std::string& text) {
    std::wstring out(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0)), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), static_cast<int>(out.size()));
    return out;
}

/// Un argument tel que les programmes de Windows le relisent : guillemets, et barres obliques qui les précèdent, doublés.
std::wstring quoted(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) return arg;
    std::wstring out = L"\"";
    std::size_t slashes = 0;
    for (const wchar_t c : arg) {
        if (c == L'\\') { ++slashes; continue; }
        out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        out += c;
        slashes = 0;
    }
    out.append(slashes * 2, L'\\');
    return out + L'"';
}

/// Notre environnement, les variables voulues en plus et les autres en moins.
std::wstring environmentFor(const ChildProgram::Launch& launch) {
    const auto lower = [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; };
    std::map<std::wstring, std::wstring, decltype(lower)> all(lower);
    if (wchar_t* block = GetEnvironmentStringsW()) {
        for (const wchar_t* one = block; *one; one += std::wcslen(one) + 1) {
            const std::wstring_view text(one);
            if (const auto equal = text.find(L'=', 1); equal != std::wstring_view::npos) all.emplace(text.substr(0, equal), text.substr(equal + 1));
        }
        FreeEnvironmentStringsW(block);
    }
    for (const auto& name : launch.without) all.erase(wide(name));
    for (const auto& [name, value] : launch.set) all[wide(name)] = wide(value);
    std::wstring out;
    for (const auto& [name, value] : all) out += name + L'=' + value + L'\0';
    return out + L'\0';
}

std::string reason(DWORD error) {
    wchar_t* text = nullptr;
    const DWORD size = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error, 0, reinterpret_cast<wchar_t*>(&text), 0, nullptr);
    std::string out(static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(size), nullptr, 0, nullptr, nullptr)), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(size), out.data(), static_cast<int>(out.size()), nullptr, nullptr);
    LocalFree(text);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
    return out;
}

} // namespace

void ChildProgram::work(Launch launch) {
    const auto fail = [this](const std::string& why) {
        { std::lock_guard lock(mLock); mFailure = why; }
        mOver = true;
    };
    // Une tâche qui s'arrête avec tout ce qu'elle contient dès que sa dernière poignée se ferme, donc aussi si BBFx s'arrête.
    Handle job(CreateJobObjectW(nullptr, nullptr));
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits));

    // Seules les trois poignées de l'enfant passent chez lui : la liste le dit au système.
    Handle inRead, inWrite, outRead, outWrite, errRead, errWrite;
    if (!CreatePipe(inRead.put(), inWrite.put(), nullptr, 0) || !CreatePipe(outRead.put(), outWrite.put(), nullptr, 1u << 16) || !CreatePipe(errRead.put(), errWrite.put(), nullptr, 0))
        return fail(reason(GetLastError()));
    HANDLE given[] = {inRead.get(), outWrite.get(), errWrite.get()};
    for (HANDLE one : given) SetHandleInformation(one, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<char> room(size);
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = given[0];
    startup.StartupInfo.hStdOutput = given[1];
    startup.StartupInfo.hStdError = given[2];
    startup.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(room.data());
    InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &size);
    UpdateProcThreadAttribute(startup.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, given, sizeof(given), nullptr, nullptr);

    std::wstring line = quoted(launch.program.wstring());
    for (const auto& arg : launch.args) line += L' ' + quoted(wide(arg));
    auto environment = environmentFor(launch);
    PROCESS_INFORMATION info{};
    const BOOL started = CreateProcessW(launch.program.wstring().c_str(), line.data(), nullptr, nullptr, TRUE,
                                        CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT | BELOW_NORMAL_PRIORITY_CLASS, environment.data(),
                                        launch.folder.empty() ? nullptr : launch.folder.wstring().c_str(), &startup.StartupInfo, &info);
    const DWORD error = GetLastError();
    DeleteProcThreadAttributeList(startup.lpAttributeList);
    inRead.close();
    outWrite.close();
    errWrite.close();
    if (!started) return fail(reason(error));
    Handle process(info.hProcess), first(info.hThread);
    AssignProcessToJobObject(job.get(), process.get());
    ResumeThread(first.get());

    std::atomic<int> reading{2};
    std::thread feeding([&, text = std::move(launch.input)] {
        DWORD written = 0;
        for (std::size_t at = 0; at < text.size(); at += written)
            if (!WriteFile(inWrite.get(), text.data() + at, static_cast<DWORD>(std::min<std::size_t>(text.size() - at, 1u << 16)), &written, nullptr) || !written) break;
        inWrite.close();
    });
    const auto reader = [&reading](HANDLE from, auto give) {
        return std::thread([&reading, from, give] {
            char block[1 << 14];
            DWORD count = 0;
            while (ReadFile(from, block, sizeof(block), &count, nullptr) && count) give(block, count);
            --reading;
        });
    };
    std::thread out = reader(outRead.get(), [this](const char* data, std::size_t count) { take(data, count); });
    std::thread err = reader(errRead.get(), [this](const char* data, std::size_t count) { takeMessage(data, count); });

    while (WaitForSingleObject(process.get(), 20) == WAIT_TIMEOUT && !mStop) {}
    const bool stopped = mStop;
    // Tout ce qu'il a lancé s'arrête avec lui : plus rien ne tient les tuyaux.
    if (!stopped)
        for (const auto until = std::chrono::steady_clock::now() + 200ms; reading && std::chrono::steady_clock::now() < until;) std::this_thread::sleep_for(5ms);
    DWORD code = 1;
    if (!stopped) GetExitCodeProcess(process.get(), &code);
    TerminateJobObject(job.get(), 1);
    WaitForSingleObject(process.get(), 5000);
    for (const auto until = std::chrono::steady_clock::now() + kDrain; reading && std::chrono::steady_clock::now() < until;) std::this_thread::sleep_for(5ms);
    if (reading)
        for (auto* one : {&out, &err}) CancelSynchronousIo(one->native_handle());
    CancelSynchronousIo(feeding.native_handle());
    feeding.join();
    out.join();
    err.join();
    { std::lock_guard lock(mLock); if (!mPartial.empty()) mLines.push_back(std::move(mPartial)); }
    mCode = stopped ? -1 : static_cast<int>(code);
    mOver = true;
}

static std::wstring searchedFolders() {
    std::wstring out(static_cast<std::size_t>(GetEnvironmentVariableW(L"PATH", nullptr, 0)), L'\0');
    out.resize(GetEnvironmentVariableW(L"PATH", out.data(), static_cast<DWORD>(out.size())));
    return out;
}
static constexpr wchar_t kBetweenFolders = L';';
static bool canRun(const fs::path&) { return true; }

#else

namespace {

/// BBFx peut être arrêté d'un coup. Un petit `sh` attend au bout d'un tuyau que BBFx soit seul à tenir : le tuyau se ferme
/// avec lui, et tout le groupe s'arrête, y compris ce que le programme a lancé.
class Watchman {
public:
    explicit Watchman(pid_t group) {
        int line[2];
        if (pipe2(line, O_CLOEXEC)) return;
        std::string words[] = {"sh", "-c", "read -r _; kill -s KILL -- \"$0\"", std::to_string(-group)};
        char* argv[] = {words[0].data(), words[1].data(), words[2].data(), words[3].data(), nullptr};
        posix_spawn_file_actions_t files;
        posix_spawnattr_t how;
        posix_spawn_file_actions_init(&files);
        posix_spawn_file_actions_adddup2(&files, line[0], STDIN_FILENO);
        posix_spawn_file_actions_addclosefrom_np(&files, STDERR_FILENO + 1);
        posix_spawnattr_init(&how);
        posix_spawnattr_setflags(&how, POSIX_SPAWN_SETPGROUP);              // Ctrl+C dans le terminal de BBFx ne l'arrête pas
        posix_spawnattr_setpgroup(&how, 0);
        if (posix_spawn(&mPid, "/bin/sh", &files, &how, argv, environ)) mPid = -1;
        posix_spawnattr_destroy(&how);
        posix_spawn_file_actions_destroy(&files);
        ::close(line[0]);
        mLine = line[1];
    }
    ~Watchman() {
        if (mPid > 0) {                             // avant de lâcher le tuyau : il n'a plus rien à arrêter
            kill(mPid, SIGKILL);
            waitpid(mPid, nullptr, 0);
        }
        if (mLine >= 0) ::close(mLine);
    }
    Watchman(const Watchman&) = delete;
    Watchman& operator=(const Watchman&) = delete;

private:
    pid_t mPid = -1;
    int mLine = -1;
};

} // namespace

void ChildProgram::work(Launch launch) {
    int in[2], out[2], err[2], news[2];
    if (pipe2(in, O_CLOEXEC) || pipe2(out, O_CLOEXEC) || pipe2(err, O_CLOEXEC) || pipe2(news, O_CLOEXEC)) {
        { std::lock_guard lock(mLock); mFailure = std::strerror(errno); }
        mOver = true;
        return;
    }
    // Tout se prépare avant `fork` : l'enfant n'a droit qu'à des appels du système.
    std::vector<std::string> words{launch.program.string()}, settings;
    words.insert(words.end(), launch.args.begin(), launch.args.end());
    for (char** one = environ; *one; ++one) {
        const std::string text = *one, name = text.substr(0, text.find('='));
        const bool dropped = std::find(launch.without.begin(), launch.without.end(), name) != launch.without.end()
            || std::any_of(launch.set.begin(), launch.set.end(), [&](const auto& set) { return set.first == name; });
        if (!dropped) settings.push_back(text);
    }
    for (const auto& [name, value] : launch.set) settings.push_back(name + "=" + value);
    std::vector<char*> argv, envp;
    for (auto& one : words) argv.push_back(one.data());
    for (auto& one : settings) envp.push_back(one.data());
    argv.push_back(nullptr);
    envp.push_back(nullptr);
    const std::string folder = launch.folder.string();
    const pid_t parent = getpid();
    const pid_t child = fork();
    if (child == 0) {
        setpgid(0, 0);                              // son groupe à lui : l'arrêter arrête ce qu'il a lancé
        prctl(PR_SET_PDEATHSIG, SIGKILL);           // il s'arrête avec BBFx, même si celui-ci s'arrête brutalement
        if (getppid() != parent) _exit(127);
        dup2(in[0], STDIN_FILENO);
        dup2(out[1], STDOUT_FILENO);
        dup2(err[1], STDERR_FILENO);
        // Le tuyau des nouvelles se ferme si le programme démarre ; sinon il dit pourquoi.
        const int news1 = dup2(news[1], STDERR_FILENO + 1);
        fcntl(news1, F_SETFD, FD_CLOEXEC);
        close_range(static_cast<unsigned>(news1) + 1, ~0U, 0);
        setpriority(PRIO_PROCESS, 0, 10);
        if (folder.empty() || chdir(folder.c_str()) == 0) execve(argv[0], argv.data(), envp.data());
        const int why = errno;
        [[maybe_unused]] const auto told = ::write(news1, &why, sizeof(why));
        _exit(127);
    }
    for (const int one : {in[0], out[1], err[1], news[1]}) ::close(one);
    int why = child < 0 ? errno : 0;
    if (child > 0) {
        setpgid(child, child);
        if (::read(news[0], &why, sizeof(why)) != sizeof(why)) why = 0;
    }
    ::close(news[0]);
    if (why) {
        if (child > 0) waitpid(child, nullptr, 0);
        for (const int one : {in[1], out[0], err[0]}) ::close(one);
        { std::lock_guard lock(mLock); mFailure = std::strerror(why); }
        mOver = true;
        return;
    }
    std::optional<Watchman> watchman(std::in_place, child);
    fcntl(in[1], F_SETFL, O_NONBLOCK);
    std::size_t sent = 0;
    bool feeding = true, reads[2] = {true, true}, ended = false, stopped = false;
    int status = 0;
    auto until = std::chrono::steady_clock::time_point::max();
    sigset_t quiet;                                 // un programme qui n'écoute plus ne doit pas arrêter BBFx
    sigemptyset(&quiet);
    sigaddset(&quiet, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &quiet, nullptr);
    while ((reads[0] || reads[1] || !ended) && std::chrono::steady_clock::now() < until) {
        if (feeding && sent == launch.input.size()) { ::close(in[1]); feeding = false; }
        pollfd watched[] = {{reads[0] ? out[0] : -1, POLLIN, 0}, {reads[1] ? err[0] : -1, POLLIN, 0}, {feeding ? in[1] : -1, POLLOUT, 0}};
        poll(watched, 3, 20);
        char block[1 << 14];
        for (int i = 0; i < 2; ++i) {
            if (!watched[i].revents) continue;
            const auto count = ::read(watched[i].fd, block, sizeof(block));
            if (count <= 0) reads[i] = false;
            else if (i == 0) take(block, static_cast<std::size_t>(count));
            else takeMessage(block, static_cast<std::size_t>(count));
        }
        if (watched[2].revents) {
            const auto count = ::write(in[1], launch.input.data() + sent, launch.input.size() - sent);
            if (count > 0) sent += static_cast<std::size_t>(count);
            else if (errno != EAGAIN) { ::close(in[1]); feeding = false; }
        }
        if (mStop && !stopped) { kill(-child, SIGKILL); stopped = true; }
        if (!ended && waitpid(child, &status, WNOHANG) == child) {
            ended = true;
            kill(-child, SIGKILL);                  // ce qu'il a laissé derrière lui
            watchman.reset();
            until = std::chrono::steady_clock::now() + kDrain;
        }
    }
    if (feeding) ::close(in[1]);
    ::close(out[0]);
    ::close(err[0]);
    { std::lock_guard lock(mLock); if (!mPartial.empty()) mLines.push_back(std::move(mPartial)); }
    mCode = stopped || !WIFEXITED(status) ? -1 : WEXITSTATUS(status);
    mOver = true;
}

static std::string searchedFolders() {
    const char* path = std::getenv("PATH");
    return path ? path : "/usr/local/bin:/usr/bin:/bin";
}
static constexpr char kBetweenFolders = ':';
static bool canRun(const fs::path& file) { return access(file.c_str(), X_OK) == 0; }

#endif

fs::path ChildProgram::find(const std::string& name) {
    const auto all = searchedFolders();
    for (std::size_t from = 0; from <= all.size();) {
        const auto end = std::min(all.find(kBetweenFolders, from), all.size());
        const fs::path folder(all.substr(from, end - from));
        std::error_code ec;
        // Un dossier relatif dépendrait de l'endroit où est BBFx : il ne compte pas.
        if (const auto file = folder / name; folder.is_absolute() && fs::is_regular_file(file, ec) && canRun(file)) return file;
        from = end + 1;
    }
    return {};
}

} // namespace bbfx
