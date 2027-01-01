#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace bbfx {

/// Lance `line` et rend la tâche qui tient ce programme et tous ceux qu'il lance, ou rien s'il n'a pas démarré.
/// `ffmpeg.exe` n'est parfois qu'un relais (Chocolatey, Scoop, WinGet) vers le vrai : arrêter le relais seul laisserait l'autre
/// finir son travail et garder ses fichiers. Fermer la tâche arrête ce qui y vit encore, donc aussi quand BBFx s'arrête d'un coup.
inline HANDLE startTogether(char* line, DWORD flags, STARTUPINFOA& startup, HANDLE& process) {
    const HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
    PROCESS_INFORMATION info{};
    if (!CreateProcessA(nullptr, line, nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | flags, nullptr, nullptr, &startup, &info)) {
        CloseHandle(job);
        return nullptr;
    }
    AssignProcessToJobObject(job, info.hProcess);
    ResumeThread(info.hThread);
    CloseHandle(info.hThread);
    process = info.hProcess;
    return job;
}

/// Arrête la tâche et attend que plus personne n'y vive : ses fichiers peuvent alors s'effacer.
inline void stopTogether(HANDLE job) {
    // Une tâche se dit vide un instant avant que les fichiers de ses programmes soient refermés : c'est leur fin à eux qu'il faut attendre.
    struct { JOBOBJECT_BASIC_PROCESS_ID_LIST list; ULONG_PTR more[15]; } alive{};
    HANDLE programs[16] = {};
    DWORD count = 0;
    if (QueryInformationJobObject(job, JobObjectBasicProcessIdList, &alive, sizeof(alive), nullptr))
        for (DWORD i = 0; i < alive.list.NumberOfProcessIdsInList && i < 16; ++i)
            if (const HANDLE one = OpenProcess(SYNCHRONIZE, FALSE, static_cast<DWORD>(alive.list.ProcessIdList[i]))) programs[count++] = one;
    TerminateJobObject(job, 1);
    for (DWORD i = 0; i < count; ++i) { WaitForSingleObject(programs[i], 5000); CloseHandle(programs[i]); }
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION left{};
    for (int i = 0; i < 500 && QueryInformationJobObject(job, JobObjectBasicAccountingInformation, &left, sizeof(left), nullptr) && left.ActiveProcesses > 0; ++i) Sleep(10);
}

} // namespace bbfx
#else
#include <fcntl.h>
#include <sys/resource.h>
#include <unistd.h>

namespace bbfx {

/// Dans l'enfant né de `fork`, une fois ses sorties en place et juste avant `exec`.
/// Il ne garde ni nos tuyaux ni nos connexions : un tuyau resté ouvert ferait attendre ffmpeg sans fin, un port resterait pris.
/// `fedByUs` : il lit ce que BBFx lui envoie ; sinon son entrée est vide, et il ne prend pas le clavier du terminal.
/// `background` : il passe après le spectacle, comme sous Windows.
inline void settleChild(bool fedByUs, bool background) {
    if (!fedByUs)
        if (const int nothing = ::open("/dev/null", O_RDONLY); nothing >= 0) dup2(nothing, STDIN_FILENO);
    close_range(STDERR_FILENO + 1, ~0U, 0);
    if (background) setpriority(PRIO_PROCESS, 0, 10);
}

} // namespace bbfx
#endif
