#pragma once

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <winsock2.h>
#  include <windows.h>
#else
#  include <fcntl.h>
#  include <sys/socket.h>
#endif

namespace bbfx {

#ifdef _WIN32
using NativeSocket = SOCKET;
#else
using NativeSocket = int;
#endif

/// Cette prise reste à BBFx : un programme lancé ensuite (ffmpeg, un script, un assistant) n'en hérite pas. Sinon, encore
/// ouvert après BBFx, il garderait le port, et BBFx relancé le trouverait occupé.
inline void keepOurs(NativeSocket s) {
#ifdef _WIN32
    if (s != INVALID_SOCKET) SetHandleInformation(reinterpret_cast<HANDLE>(s), HANDLE_FLAG_INHERIT, 0);
#else
    if (s >= 0) fcntl(s, F_SETFD, fcntl(s, F_GETFD) | FD_CLOEXEC);
#endif
}

/// `socket()`, pour BBFx seul.
inline NativeSocket ownSocket(int family, int type, int protocol) {
    const NativeSocket s = ::socket(family, type, protocol);
    keepOurs(s);
    return s;
}

} // namespace bbfx
