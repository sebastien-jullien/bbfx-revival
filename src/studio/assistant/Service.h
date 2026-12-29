#pragma once

#include "Provider.h"

#include <filesystem>
#include <memory>
#include <string>

/// Un service en ligne qui parle comme l'API d'OpenAI (`/chat/completions`), ou un programme de ce PC qui fait de même.
/// L'échange est tenu ici : la question, les outils demandés, leurs réponses, la suite.
namespace bbfx::assistant {

struct ServiceAccess {
    std::string address, key;                   ///< la clé en clair, le temps de cette réponse ; vide pour un programme local
    std::filesystem::path pictures;             ///< où sont les photos que rendent les outils
};

std::unique_ptr<Answering> askService(ServiceAccess access, Question question, CallTool call);

} // namespace bbfx::assistant
