#include "AnyCaseFolder.h"

#ifndef _WIN32

#include "FolderOrder.h"

#include <OgreArchive.h>
#include <OgreArchiveFactory.h>
#include <OgreArchiveManager.h>
#include <OgreFileSystem.h>
#include <OgreStringConverter.h>
#include <OgreStringVector.h>

#include <map>
#include <memory>
#include <mutex>

namespace bbfx {

namespace {

/// Le dossier d'OGRE, comme sous Windows : un nom se trouve sans regarder ses majuscules, et les fichiers viennent par ordre
/// alphabétique. OGRE lit les matières dans cet ordre, et l'une peut avoir besoin d'une autre.
class AnyCaseFolder : public Ogre::Archive {
public:
    AnyCaseFolder(Ogre::Archive* inner, const Ogre::String& type) : Archive(inner->getName(), type), mInner(inner) { mReadOnly = inner->isReadOnly(); }

    bool isCaseSensitive() const override { return false; }
    void load() override { mInner->load(); }
    void unload() override { mInner->unload(); }
    Ogre::DataStreamPtr open(const Ogre::String& name, bool readOnly) const override { return mInner->open(real(name), readOnly); }
    Ogre::DataStreamPtr create(const Ogre::String& name) override { return mInner->create(name); }
    void remove(const Ogre::String& name) override { mInner->remove(name); }
    Ogre::StringVectorPtr list(bool recursive, bool dirs) const override { return find("*", recursive, dirs); }
    Ogre::FileInfoListPtr listFileInfo(bool recursive, bool dirs) const override { return findFileInfo("*", recursive, dirs); }
    Ogre::StringVectorPtr find(const Ogre::String& pattern, bool recursive, bool dirs) const override {
        const auto files = findFileInfo(pattern, recursive, dirs);
        auto names = std::make_shared<Ogre::StringVector>();
        for (const auto& file : *files) names->push_back(file.filename);
        return names;
    }
    Ogre::FileInfoListPtr findFileInfo(const Ogre::String& pattern, bool recursive, bool dirs) const override {
        const bool named = pattern.find('/') == Ogre::String::npos;     // sinon, c'est OGRE qui cherche dans le sous-dossier
        auto files = mInner->findFileInfo(named ? "*" : pattern, recursive, dirs);
        if (named) std::erase_if(*files, [&](const Ogre::FileInfo& file) { return !Ogre::StringUtil::match(file.basename, pattern, false); });
        // Les fichiers d'un dossier avant ceux de ses sous-dossiers.
        const auto rank = [](const Ogre::FileInfo& file) { return rankOfName(file.path) + '\x01' + rankOfName(file.basename); };
        std::sort(files->begin(), files->end(), [&](const Ogre::FileInfo& a, const Ogre::FileInfo& b) { return rank(a) < rank(b); });
        for (auto& file : *files) file.archive = this;                  // ces fichiers se rouvrent par nous, pas par le dossier d'OGRE
        return files;
    }
    bool exists(const Ogre::String& name) const override { return mInner->exists(real(name)); }
    time_t getModifiedTime(const Ogre::String& name) const override { return mInner->getModifiedTime(real(name)); }

private:
    static Ogre::String lower(Ogre::String name) {
        Ogre::StringUtil::toLowerCase(name);
        return name;
    }

    Ogre::String real(const Ogre::String& name) const {
        if (name.empty() || name.front() == '/' || mInner->exists(name)) return name;
        const std::lock_guard lock(mMutex);
        const auto key = lower(name);
        if (const auto known = mNames.find(key); known != mNames.end() && mInner->exists(known->second)) return known->second;
        // Le contenu du dossier se relève une fois ; un fichier ajouté depuis s'y trouve par son vrai nom.
        if (!mListed) {
            mListed = true;
            const auto files = mInner->list(true, false);
            for (const auto& file : *files) mNames.emplace(lower(file), file);
            if (const auto found = mNames.find(key); found != mNames.end()) return found->second;
        }
        return name;
    }

    std::unique_ptr<Ogre::Archive> mInner;
    mutable std::mutex mMutex;
    mutable std::map<Ogre::String, Ogre::String> mNames;       ///< nom en minuscules, nom du fichier
    mutable bool mListed = false;
};

class AnyCaseFactory : public Ogre::ArchiveFactory {
public:
    const Ogre::String& getType() const override {
        static const Ogre::String type = kResourceFolder;
        return type;
    }
    using Ogre::ArchiveFactory::createInstance;
    Ogre::Archive* createInstance(const Ogre::String& name, bool readOnly) override { return new AnyCaseFolder(mFolders.createInstance(name, readOnly), getType()); }
    void destroyInstance(Ogre::Archive* folder) override { delete folder; }

private:
    Ogre::FileSystemArchiveFactory mFolders;
};

} // namespace

void useAnyCaseFolders() {
    static AnyCaseFactory factory;
    Ogre::ArchiveManager::getSingleton().addArchiveFactory(&factory);
}

} // namespace bbfx

#endif
