#!/usr/bin/env python3
"""Lance un BBFx d'essai et le finit d'une façon qu'il n'a pas choisie : pour voir si ses lampes s'éteignent.

    python -B tests/end_studio.py <console|session|hangup> <fichier attendu> <journal> <programme> [arguments…]

Il attend que le fichier apparaisse, que BBFx écrit quand ses lampes sont allumées, puis :
    console     la fenêtre de console se ferme (Windows : Ctrl+Pause, traité comme la croix)
    session     la session Windows se termine : la fenêtre l'apprend, puis le programme est arrêté sans autre avis
    hangup      le terminal se ferme (Linux)
Rend le code 0 si le programme a fini, ou a pu être arrêté.
"""
import os
import signal
import subprocess
import sys
import time

way, ready, log, command = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]
windows = os.name == "nt"
with open(log, "wb") as out:
    studio = subprocess.Popen(command, stdout=out, stderr=out, stdin=subprocess.DEVNULL,
                              creationflags=subprocess.CREATE_NEW_PROCESS_GROUP if windows else 0)
    until = time.monotonic() + 90
    while not os.path.exists(ready) and studio.poll() is None and time.monotonic() < until:
        time.sleep(0.1)
    if studio.poll() is not None or not os.path.exists(ready):
        studio.kill()
        sys.exit("le programme n'a jamais allumé ses lampes")
    if way == "console":
        os.kill(studio.pid, signal.CTRL_BREAK_EVENT)
    elif way == "hangup":
        os.kill(studio.pid, signal.SIGHUP)
    else:
        import ctypes
        from ctypes import wintypes
        user, found = ctypes.windll.user32, []

        @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
        def look(window, _):
            owner = wintypes.DWORD()
            user.GetWindowThreadProcessId(window, ctypes.byref(owner))
            if owner.value == studio.pid:
                found.append(window)
            return True

        user.EnumWindows(look, 0)
        answer = ctypes.c_size_t()
        for window in found:            # WM_ENDSESSION, « la session se termine »
            user.SendMessageTimeoutW(wintypes.HWND(window), 0x0016, wintypes.WPARAM(1), wintypes.LPARAM(0), 2, 5000, ctypes.byref(answer))
        studio.kill()
    try:
        studio.wait(20)
    except subprocess.TimeoutExpired:
        studio.kill()
        sys.exit("le programme n'a pas fini")
