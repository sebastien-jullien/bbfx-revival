#pragma once

#include "Provider.h"
#include "../../core/ChildProgram.h"

#include <chrono>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>

/// Claude Code et Codex : où ils sont, comment les lancer sans rien d'autre que nos outils, et ce qu'ils proposent.
/// Ce qui lance un programme prend du temps : jamais dans le fil de l'image.
namespace bbfx::assistant {

/// Le programme choisi à la main, sinon celui du PC ; pour Codex, le plus récent. Vide s'il n'y en a pas.
std::filesystem::path findProgram(const std::string& provider, const std::string& chosen);
/// Son numéro de version, tel qu'il le donne ; vide s'il ne répond pas.
std::string versionOf(const std::filesystem::path& program);
/// Avant, égale ou après (−1, 0, 1). Une version publiée passe après ses essais, une version illisible avant toutes.
int compareVersions(const std::string& a, const std::string& b);

/// Les fonctions de Codex à couper, d'après la liste qu'il en donne lui-même. Lève une exception si elle ne se
/// reconnaît pas : il garderait le droit de lancer des commandes sur le PC.
std::vector<std::string> featuresToCut(const std::string& list);
/// Attente la plus longue d'une réponse courte (version, compte, liste des outils) : une minute d'office.
void waitForPrograms(std::chrono::milliseconds patience);

/// La commande d'une réponse. Écrit le guide et la configuration du pont dans le dossier de travail.
ChildProgram::Launch commandFor(const std::string& provider, const std::filesystem::path& program, const Question& question);

/// Un modèle, et les efforts de réflexion qu'il accepte.
struct Model {
    std::string id, name;
    bool current = true;                        ///< faux : une génération précédente
    std::vector<std::string> efforts;
    std::string usualEffort;
};
/// Ceux que propose l'abonnement, lus dans le catalogue que chaque programme tient sur le PC.
struct Models {
    std::vector<Model> all;
    std::string chosenModel, chosenEffort;      ///< ceux de la configuration du programme
    const Model* find(const std::string& id) const;
};
Models modelsOf(const std::string& provider);
/// Le nom d'un effort dans la langue de l'interface.
std::string effortName(const std::string& effort);
/// Le modèle et l'effort à demander : le choix, sinon ceux du programme. Un effort que le modèle refuse est laissé vide.
std::pair<std::string, std::string> wantedModel(const std::string& provider, const Models& models, const std::string& model, const std::string& effort);

/// Une étape de la vérification.
struct Check {
    enum class State { Good, Warning, Bad } state = State::Good;
    std::string text;
};
/// Le programme, sa version, sa connexion à l'abonnement. Rien ne part en ligne.
std::vector<Check> checkProgram(const std::string& provider, const std::string& chosen);

} // namespace bbfx::assistant
