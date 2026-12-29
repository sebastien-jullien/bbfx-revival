#pragma once

#include "../SettingsManager.h"
#include "../assistant/Programs.h"

#include <filesystem>
#include <functional>
#include <future>
#include <string>
#include <vector>

namespace bbfx::assistant {
class Assistant;
class Channel;
}

namespace bbfx {

/// Les réglages de l'assistant, dans la fenêtre Settings : qui répond, avec quoi, dans quelles limites.
class AssistantSetUp {
public:
    AssistantSetUp(assistant::Assistant& assistant, assistant::Channel& channel) : mAssistant(assistant), mChannel(channel) {}
    ~AssistantSetUp();

    /// Dessine ces réglages. Rien n'est gardé avant **Save**.
    void render(AssistantSettings& edit);
    /// La fenêtre se ferme : une vérification en cours s'arrête.
    void closed();

    /// Ce qu'un autre programme d'IA doit savoir pour rejoindre BBFx, dans la forme que ces programmes attendent.
    std::string configuration() const;
    /// Choisit un programme sur le disque ; donné par le Studio.
    std::function<std::string()> chooseProgram;

private:
    void renderProgram(AssistantSettings& edit, AssistantChoice& choice);
    void renderService(AssistantSettings& edit, AssistantChoice& choice);
    void renderCheck(AssistantSettings& edit, AssistantChoice& choice);

    assistant::Assistant& mAssistant;
    assistant::Channel& mChannel;
    std::future<std::string> mLooking;          // les programmes de ce PC, cherchés dans un autre fil
    bool mLooked = false;
    std::string mModelsOf;
    assistant::Models mModels;
    char mKey[512] = {};
};

} // namespace bbfx
