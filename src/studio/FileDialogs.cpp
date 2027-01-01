#include "FileDialogs.h"
#include "../core/Language.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <sstream>

#include <SDL3/SDL.h>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <commdlg.h>
#else
#  include "../core/UserPaths.h"
#  include <atomic>
#  include <filesystem>
#  include <iostream>
#  include <vector>
#endif

namespace bbfx {

std::string namedAs(const std::string& path, const std::string& masks) {
    const auto dot = path.find_last_of('.'), folder = path.find_last_of("/\\");
    const auto lower = [](std::string text) {
        std::ranges::transform(text, text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return text;
    };
    const std::string end = dot == std::string::npos || (folder != std::string::npos && dot < folder) ? "" : lower(path.substr(dot + 1));
    std::string first;
    for (std::istringstream list(masks); std::getline(list, first, ';');) if (!end.empty() && lower(first) == end) return path;
    first = masks.substr(0, masks.find(';'));
    return path.empty() || first.empty() || first == "*" ? path : path + "." + first;
}

#ifdef _WIN32
namespace {
/// Les noms des filtres « nom\0*.a\0 », dans la langue choisie.
std::string shownFilter(const char* pairs) {
    std::string out;
    for (const char* at = pairs; at && *at;) {
        const std::string name = at;
        at += name.size() + 1;
        const std::string masks = at;
        at += masks.size() + 1;
        out += tr(name) + '\0' + masks + '\0';
    }
    return out + '\0';
}

/// La fenêtre qui attend la réponse : celle des fichiers reste devant et la bloque.
HWND ownerOf(SDL_Window* window) {
    void* own = window ? SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr) : nullptr;
    return own ? static_cast<HWND>(own) : GetActiveWindow();
}
} // namespace

std::string openFileDialog(SDL_Window* owner, const char* filter, const char* title) {
    char filename[MAX_PATH] = {};
    const std::string filters = shownFilter(filter);
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = ownerOf(owner);
    ofn.lpstrFilter = filters.c_str();
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) return std::string(filename);
    return {};
}

std::string saveFileDialog(SDL_Window* owner, const char* filter, const char* title, const char* defaultName) {
    char filename[MAX_PATH] = {};
    if (defaultName) std::strncpy(filename, defaultName, MAX_PATH - 1);
    const std::string filters = shownFilter(filter);
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = ownerOf(owner);
    ofn.lpstrFilter = filters.c_str();
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = title;
    // Extension ajoutée d'office : celle du filtre.
    const std::string extension = filter ? std::string(filter + std::strlen(filter) + 1) : "";
    ofn.lpstrDefExt = extension.size() > 2 ? extension.c_str() + 2 : nullptr;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (GetSaveFileNameA(&ofn)) return std::string(filename);
    // Un nom proposé que Windows refuse ne doit pas empêcher la fenêtre de s'ouvrir.
    if (CommDlgExtendedError() == 0) return {};
    filename[0] = 0;
    return GetSaveFileNameA(&ofn) ? std::string(filename) : std::string();
}
#else
namespace {

/// Ce que la fenêtre du bureau a répondu ; elle peut le faire depuis un autre fil.
struct Answer {
    std::atomic<bool> done{false};
    std::string path, error;
};

void SDLCALL noted(void* user, const char* const* files, int) {
    auto& answer = *static_cast<Answer*>(user);
    if (!files) answer.error = SDL_GetError();
    else if (*files) answer.path = *files;
    answer.done = true;
}

/// Traduit les paires « nom\0*.a;*.b\0 » en filtres de SDL : « a;b », ou « * » pour tout.
struct Filters {
    std::vector<std::string> texts;
    std::vector<SDL_DialogFileFilter> list;
    std::string masks;              ///< toutes les extensions proposées, « a;b », sans « * »

    explicit Filters(const char* pairs) {
        for (const char* at = pairs; at && *at;) {
            const std::string name = at;
            at += name.size() + 1;
            std::string mine = at;
            at += mine.size() + 1;
            for (std::size_t star; (star = mine.find("*.")) != std::string::npos;) mine.erase(star, 2);
            const bool all = mine.find('*') != std::string::npos;
            if (!all) masks += (masks.empty() ? "" : ";") + mine;
            texts.push_back(tr(name));
            texts.push_back(all ? "*" : mine);
        }
        for (std::size_t i = 0; i + 1 < texts.size(); i += 2) list.push_back({texts[i].c_str(), texts[i + 1].c_str()});
    }
};

/// Attend la réponse, comme la fenêtre de Windows : l'image reprend ensuite. SDL parle au bureau pendant l'attente.
std::string wait(Answer& answer) {
    while (!answer.done) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    if (!answer.error.empty()) std::cerr << "[Studio] No file window on this desktop: " << answer.error << " (install xdg-desktop-portal or zenity)" << std::endl;
    return answer.path;
}

/// `name` : nom proposé, avec ou sans son dossier. Sans dossier, la fenêtre s'ouvre sur celui du dernier choix, d'abord celui des
/// fichiers de l'utilisateur, comme sous Windows.
std::string ask(SDL_FileDialogType type, SDL_Window* owner, const Filters& filters, const char* title, const std::string& name) {
    static std::filesystem::path sLast;
    Answer answer;
    // Un chemin qui finit par « / » est un dossier.
    const auto where = ((sLast.empty() ? UserPaths::documentsDir() : sLast) / name).string();
    const SDL_PropertiesID settings = SDL_CreateProperties();
    SDL_SetPointerProperty(settings, SDL_PROP_FILE_DIALOG_WINDOW_POINTER, owner);
    SDL_SetPointerProperty(settings, SDL_PROP_FILE_DIALOG_FILTERS_POINTER, const_cast<SDL_DialogFileFilter*>(filters.list.data()));
    SDL_SetNumberProperty(settings, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, static_cast<Sint64>(filters.list.size()));
    SDL_SetStringProperty(settings, SDL_PROP_FILE_DIALOG_TITLE_STRING, title);
    SDL_SetStringProperty(settings, SDL_PROP_FILE_DIALOG_LOCATION_STRING, where.c_str());
    SDL_ShowFileDialogWithProperties(type, &noted, &answer, settings);
    const auto path = wait(answer);
    SDL_DestroyProperties(settings);
    if (!path.empty()) sLast = std::filesystem::path(path).parent_path();
    return path;
}

/// Vrai si l'on accepte de remplacer ce fichier.
bool mayReplace(SDL_Window* owner, const std::string& path) {
    const std::string text = trWith("{} already exists. Replace it?", path.substr(path.find_last_of('/') + 1));
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, tr("Cancel")},
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, tr("Replace")},
    };
    const SDL_MessageBoxData question = {SDL_MESSAGEBOX_WARNING, owner, tr("Replace the file"), text.c_str(), 2, buttons, nullptr};
    int answer = 0;
    return SDL_ShowMessageBox(&question, &answer) && answer == 1;
}

} // namespace

std::string openFileDialog(SDL_Window* owner, const char* filter, const char* title) {
    return ask(SDL_FILEDIALOG_OPENFILE, owner, Filters(filter), title, "");
}

std::string saveFileDialog(SDL_Window* owner, const char* filter, const char* title, const char* defaultName) {
    const Filters filters(filter);
    std::string proposed = defaultName ? defaultName : "";
    for (;;) {
        auto path = ask(SDL_FILEDIALOG_SAVEFILE, owner, filters, title, proposed);
        // Extension ajoutée d'office : celle du filtre. Le bureau n'a pas pu voir que ce fichier-là existe.
        const auto full = namedAs(path, filters.masks);
        if (full == path || !std::filesystem::exists(full) || mayReplace(owner, full)) return full;
        proposed = full;
    }
}
#endif

} // namespace bbfx
