#include "CrashDump.h"
#include "UserPaths.h"
#include "Version.h"
#include "../light/DmxSender.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <dbghelp.h>
#pragma comment(lib, "comctl32.lib")
#else
#include <execinfo.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#include <SDL3/SDL_video.h>

#include <algorithm>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace bbfx {

namespace {

namespace fs = std::filesystem;

#ifdef _WIN32
constexpr const char* kExtension = ".dmp";
#else
constexpr const char* kExtension = ".txt";
#endif
constexpr std::size_t kKept = 5;

fs::path folder() { return UserPaths::settingsDir() / "crashes"; }

void removeOld(std::size_t kept) {
    std::error_code ec;
    std::vector<fs::path> dumps;
    for (const auto& entry : fs::directory_iterator(folder(), ec))
        if (entry.path().extension() == kExtension) dumps.push_back(entry.path());
    std::sort(dumps.begin(), dumps.end());   // leur nom est leur date
    for (std::size_t i = 0; i + kept < dumps.size(); ++i) fs::remove(dumps[i], ec);
}

} // namespace

#ifdef _WIN32

namespace {

constexpr DWORD kUncaught = 0xE0424258;   // une erreur C++ que personne n'a reprise

// Le rapport s'écrit depuis un fil à part, prêt d'avance : celui qui s'arrête tient parfois un verrou que l'écriture
// demande, et le programme ne se fermerait jamais.
constexpr DWORD kPatience = 10000;        // en millisecondes
constexpr std::size_t kRoom = 1024;
wchar_t gFolder[kRoom] = {};
HANDLE gAsked = nullptr, gDone = nullptr, gWriter = nullptr;
EXCEPTION_POINTERS* gStopped = nullptr;
DWORD gThread = 0;

void say(const char* text) {
    DWORD sent = 0;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, static_cast<DWORD>(lstrlenA(text)), &sent, nullptr);
}

/// Windows seul, sans la bibliothèque du C : même sa mise en forme passe par la mémoire du programme, peut-être abîmée ou
/// verrouillée par la faute.
void keepState() {
    SYSTEMTIME now;
    GetLocalTime(&now);
    CreateDirectoryW(gFolder, nullptr);
    wchar_t file[kRoom + 64] = {};
    HANDLE out = INVALID_HANDLE_VALUE;
    for (int again = 1; again < 10 && out == INVALID_HANDLE_VALUE; ++again) {
        lstrcpyW(file, gFolder);
        wsprintfW(file + lstrlenW(file), L"\\BBFx_%04d-%02d-%02d_%02d-%02d-%02d", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
        if (again > 1) wsprintfW(file + lstrlenW(file), L"_%d", again);
        lstrcpyW(file + lstrlenW(file), L".dmp");
        out = CreateFileW(file, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    if (out == INVALID_HANDLE_VALUE) return;
    MINIDUMP_EXCEPTION_INFORMATION where{gThread, gStopped, FALSE};
    // Les piles et les modules : quelques Mo, sans le contenu des projets ni les réglages.
    const bool written = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), out,
        static_cast<MINIDUMP_TYPE>(MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules), &where, nullptr, nullptr) != FALSE;
    CloseHandle(out);
    char head[128] = {}, place[3 * (kRoom + 64)] = {};
    wsprintfA(head, "[Crash] BBFx %s stopped (0x%lx). Its state %s ", BBFX_VERSION_STRING, gStopped->ExceptionRecord->ExceptionCode, written ? "is kept in" : "could not be kept in");
    WideCharToMultiByte(CP_UTF8, 0, file, -1, place, static_cast<int>(sizeof(place)) - 1, nullptr, nullptr);
    say(head); say(place); say("\r\n");
}

DWORD WINAPI waitToKeep(void*) {
    WaitForSingleObject(gAsked, INFINITE);
    keepState();
    SetEvent(gDone);
    try { removeOld(kKept); } catch (...) {}
    return 0;
}

LONG WINAPI write(EXCEPTION_POINTERS* stopped) {
    static LONG once = 0;
    if (InterlockedExchange(&once, 1)) return EXCEPTION_CONTINUE_SEARCH;
    light::DmxSender::lastBreath();     // d'abord les lampes : la suite peut échouer
    gStopped = stopped;
    gThread = GetCurrentThreadId();
    if (!gWriter) { keepState(); return EXCEPTION_CONTINUE_SEARCH; }
    SetEvent(gAsked);
    // Sans réponse, le programme finit quand même, avec le code de sa faute.
    if (WaitForSingleObject(gDone, kPatience) != WAIT_OBJECT_0) TerminateProcess(GetCurrentProcess(), stopped->ExceptionRecord->ExceptionCode);
    WaitForSingleObject(gWriter, 500);  // les anciens rapports s'effacent, si la mémoire le permet
    return EXCEPTION_CONTINUE_SEARCH;
}

/// Un tas abîmé arrête le programme sans passer par le filtre. Celui-ci en est encore prévenu : juste le temps d'éteindre.
LONG WINAPI warn(EXCEPTION_POINTERS* stopped) {
    if (stopped->ExceptionRecord->ExceptionCode == STATUS_HEAP_CORRUPTION) light::DmxSender::lastBreath();
    return EXCEPTION_CONTINUE_SEARCH;
}

/// Console fermée, session fermée, PC éteint. Ctrl+C n'en est pas : SDL en fait une fermeture ordinaire.
BOOL WINAPI consoleEnds(DWORD what) {
    if (what != CTRL_C_EVENT) light::DmxSender::lastBreath();
    return FALSE;                       // la suite est à Windows
}

LRESULT CALLBACK sessionEnds(HWND window, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (message == WM_ENDSESSION && w) light::DmxSender::lastBreath();
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, &sessionEnds, id);
    return DefSubclassProc(window, message, w, l);
}

} // namespace

void watchSessionEnd(SDL_Window* window) {
    if (auto* handle = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr)))
        SetWindowSubclass(handle, &sessionEnds, 1, 0);
}

void keepCrashDumps() {
    try {
        const std::wstring place = folder().wstring();
        if (place.size() < kRoom) std::copy(place.begin(), place.end(), gFolder);
    } catch (...) {}
    gAsked = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    gDone = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (gAsked && gDone) gWriter = CreateThread(nullptr, 0, &waitToKeep, nullptr, 0, nullptr);
    SetUnhandledExceptionFilter(&write);
    AddVectoredExceptionHandler(0, &warn);
    SetConsoleCtrlHandler(&consoleEnds, TRUE);
    // Quand c'est la pile qui déborde, il en faut encore un peu pour éteindre et écrire.
    ULONG room = 128 * 1024;
    SetThreadStackGuarantee(&room);
    // Un argument refusé par la bibliothèque du C finit le programme sans rien dire : autant que ce soit par le filtre.
    _set_invalid_parameter_handler([](const wchar_t*, const wchar_t*, const wchar_t*, unsigned, std::uintptr_t) { RaiseException(kUncaught, EXCEPTION_NONCONTINUABLE, 0, nullptr); });
    // Une vérification qui échoue arrête le programme par `abort`, sans passer par le filtre.
    std::signal(SIGABRT, [](int) { RaiseException(kUncaught, EXCEPTION_NONCONTINUABLE, 0, nullptr); });
    std::set_terminate([] {
        if (const auto error = std::current_exception()) {
            try { std::rethrow_exception(error); }
            catch (const std::exception& e) { std::cerr << "[Crash] " << e.what() << std::endl; }
            catch (...) {}
        }
        RaiseException(kUncaught, EXCEPTION_NONCONTINUABLE, 0, nullptr);
    });
}

#else

namespace {

/// Écrit où le programme s'est arrêté, puis laisse le système finir : code de sortie et copie mémoire
/// (`coredumpctl`) restent ceux d'un arrêt brutal.
void write(int signal) {
    static volatile std::sig_atomic_t once = 0;
    std::signal(signal, SIG_DFL);
    if (once) { std::raise(signal); return; }
    once = 1;
    ::alarm(10);        // si la mémoire est trop abîmée pour écrire, ne pas rester bloqué
    light::DmxSender::lastBreath();     // d'abord les lampes : la suite peut échouer
    void* calls[128];
    const int count = ::backtrace(calls, 128);
    try {
        std::error_code ec;
        fs::create_directories(folder(), ec);
        removeOld(kKept - 1);
        const auto file = UserPaths::datedFile(folder(), kExtension);
        const int out = ::open(file.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0600);
        if (out >= 0) {
            const std::string head = std::string("BBFx ") + BBFX_VERSION_STRING + " stopped: " + ::strsignal(signal) + "\n\n";
            [[maybe_unused]] const auto written = ::write(out, head.data(), head.size());
            ::backtrace_symbols_fd(calls, count, out);
            // Où chaque bibliothèque était chargée : de quoi retrouver la ligne avec addr2line.
            const std::string line = "\n";
            [[maybe_unused]] const auto blank = ::write(out, line.data(), line.size());
            if (const int maps = ::open("/proc/self/maps", O_RDONLY); maps >= 0) {
                char part[4096];
                for (ssize_t got; (got = ::read(maps, part, sizeof(part))) > 0;) [[maybe_unused]] const auto copied = ::write(out, part, static_cast<std::size_t>(got));
                ::close(maps);
            }
            ::close(out);
        }
        std::cerr << "[Crash] BBFx " << BBFX_VERSION_STRING << " stopped (" << ::strsignal(signal)
                  << (out >= 0 ? "). Its state is kept in " : "). Its state could not be kept in ") << file.string() << std::endl;
    } catch (...) {}
    std::raise(signal);
}

/// Le terminal se ferme : les lampes d'abord, puis la fin que le système voulait.
void hangUp(int signal) {
    light::DmxSender::lastBreath();
    std::signal(signal, SIG_DFL);
    std::raise(signal);
}

} // namespace

void watchSessionEnd(SDL_Window*) {}

void keepCrashDumps() {
    void* first[1];
    ::backtrace(first, 1);      // charge dès maintenant la bibliothèque dont l'arrêt aura besoin
    // Une pile à part : la nôtre est inutilisable quand c'est elle qui déborde.
    static char room[1 << 16];
    stack_t apart{};
    apart.ss_sp = room;
    apart.ss_size = sizeof(room);
    ::sigaltstack(&apart, nullptr);
    struct sigaction action{};
    action.sa_handler = &write;
    action.sa_flags = SA_ONSTACK;
    for (const int signal : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT}) ::sigaction(signal, &action, nullptr);
    struct sigaction before{};
    action.sa_handler = &hangUp;
    if (::sigaction(SIGHUP, nullptr, &before) == 0 && before.sa_handler == SIG_DFL) ::sigaction(SIGHUP, &action, nullptr);     // `nohup` reste respecté
    std::set_terminate([] {
        if (const auto error = std::current_exception()) {
            try { std::rethrow_exception(error); }
            catch (const std::exception& e) { std::cerr << "[Crash] " << e.what() << std::endl; }
            catch (...) {}
        }
        std::abort();
    });
}

#endif

} // namespace bbfx
