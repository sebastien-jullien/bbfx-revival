#include "CrashDump.h"
#include "UserPaths.h"
#include "Version.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>

#include <algorithm>
#include <csignal>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#endif

namespace bbfx {

#ifdef _WIN32

namespace {

namespace fs = std::filesystem;

constexpr DWORD kUncaught = 0xE0424258;   // une erreur C++ que personne n'a reprise
constexpr std::size_t kKept = 5;

fs::path folder() { return UserPaths::settingsDir() / "crashes"; }

void removeOld() {
    std::error_code ec;
    std::vector<fs::path> dumps;
    for (const auto& entry : fs::directory_iterator(folder(), ec))
        if (entry.path().extension() == ".dmp") dumps.push_back(entry.path());
    std::sort(dumps.begin(), dumps.end());   // leur nom est leur date
    for (std::size_t i = 0; i + kKept <= dumps.size(); ++i) fs::remove(dumps[i], ec);
}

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

void keepCrashDumps() {}

#endif

} // namespace bbfx
