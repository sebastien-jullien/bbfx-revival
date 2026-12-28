#include "CrashDump.h"
#include "UserPaths.h"
#include "Version.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#else
#include <execinfo.h>
#include <fcntl.h>
#include <unistd.h>
#endif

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

void removeOld() {
    std::error_code ec;
    std::vector<fs::path> dumps;
    for (const auto& entry : fs::directory_iterator(folder(), ec))
        if (entry.path().extension() == kExtension) dumps.push_back(entry.path());
    std::sort(dumps.begin(), dumps.end());   // leur nom est leur date
    for (std::size_t i = 0; i + kKept <= dumps.size(); ++i) fs::remove(dumps[i], ec);
}

} // namespace

#ifdef _WIN32

namespace {

constexpr DWORD kUncaught = 0xE0424258;   // une erreur C++ que personne n'a reprise

LONG WINAPI write(EXCEPTION_POINTERS* stopped) {
    static LONG once = 0;
    if (InterlockedExchange(&once, 1)) return EXCEPTION_CONTINUE_SEARCH;
    try {
        std::error_code ec;
        fs::create_directories(folder(), ec);
        removeOld();
        const auto file = UserPaths::datedFile(folder(), ".dmp");
        const HANDLE out = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (out == INVALID_HANDLE_VALUE) return EXCEPTION_CONTINUE_SEARCH;
        MINIDUMP_EXCEPTION_INFORMATION where{GetCurrentThreadId(), stopped, FALSE};
        // Les piles et les modules : quelques Mo, sans le contenu des projets ni les réglages.
        const bool written = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), out,
            static_cast<MINIDUMP_TYPE>(MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules), &where, nullptr, nullptr) != FALSE;
        CloseHandle(out);
        std::cerr << "[Crash] BBFx " << BBFX_VERSION_STRING << " stopped (0x" << std::hex << stopped->ExceptionRecord->ExceptionCode << std::dec
                  << (written ? "). Its state is kept in " : "). Its state could not be kept in ") << file.string() << std::endl;
    } catch (...) {}
    return EXCEPTION_CONTINUE_SEARCH;
}

} // namespace

void keepCrashDumps() {
    SetUnhandledExceptionFilter(&write);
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
    void* calls[128];
    const int count = ::backtrace(calls, 128);
    try {
        std::error_code ec;
        fs::create_directories(folder(), ec);
        removeOld();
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

} // namespace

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
