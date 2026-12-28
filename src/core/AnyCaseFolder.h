#pragma once

namespace bbfx {

/// Sorte de dossier de ressources à donner à OGRE. Un projet peut nommer un fichier avec d'autres majuscules que
/// les siennes : Windows le trouve quand même. Sous Linux, ce dossier-ci le trouve aussi.
#ifdef _WIN32
inline constexpr const char* kResourceFolder = "FileSystem";
inline void useAnyCaseFolders() {}
#else
inline constexpr const char* kResourceFolder = "AnyCaseFolder";
/// À appeler une fois OGRE créé, avant de lui donner un dossier.
void useAnyCaseFolders();
#endif

} // namespace bbfx
