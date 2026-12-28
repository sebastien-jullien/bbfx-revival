#pragma once

#ifndef _WIN32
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
