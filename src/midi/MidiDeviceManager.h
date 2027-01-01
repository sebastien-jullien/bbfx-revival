#pragma once

#include "MidiDriver.h"
#include "MidiMessage.h"

#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace bbfx {

/// Appareils MIDI : ouverture, branchement en cours de séance, réception et envoi.
///
/// Les messages arrivent dans le fil du pilote. beginFrame() en fait ceux de l'image : chaque
/// lecteur les trouve tous dans messages(), sans les prendre aux autres.
///
/// Un appareil est désigné par un numéro qui lui reste tant que le programme tourne : débranché
/// puis rebranché, même sur une autre prise, il retrouve le sien.
class MidiDeviceManager {
public:
    static MidiDeviceManager* instance();

    explicit MidiDeviceManager(std::unique_ptr<MidiDriver> driver = MidiDriver::system());
    ~MidiDeviceManager();

    /// Remplace l'accès aux ports et oublie les appareils connus (essais).
    void setDriver(std::unique_ptr<MidiDriver> driver);

    // ── Appareils ───────────────────────────────────────────────────────
    /// Appareils branchés.
    std::vector<std::string> getInputDeviceNames() const { return present(mInputs); }
    std::vector<std::string> getOutputDeviceNames() const { return present(mOutputs); }
    int getInputDeviceCount() const { return static_cast<int>(getInputDeviceNames().size()); }
    int getOutputDeviceCount() const { return static_cast<int>(getOutputDeviceNames().size()); }
    /// Nom d'un appareil, branché ou non ; vide si le numéro est inconnu.
    std::string getInputDeviceName(int id) const;
    /// Numéro d'un appareil, réservé dès maintenant s'il n'a jamais été vu.
    int getInputDeviceId(const std::string& name);
    /// Numéro d'une sortie ; -1 si elle n'a jamais été branchée depuis le lancement.
    int getOutputDeviceId(const std::string& name) const;

    /// Une entrée ouverte l'est de nouveau à chaque retour de l'appareil.
    bool openInput(int id);
    void closeInput(int id);
    /// Ouvre toutes les entrées, et celles qui seront branchées plus tard.
    void openAll();

    // ── Réception ───────────────────────────────────────────────────────
    /// Début d'image : branchements, puis messages reçus depuis la précédente.
    void beginFrame();
    /// Messages de l'image en cours, les mêmes pour tous les lecteurs.
    const std::vector<MidiMessage>& messages() const { return mMessages; }
    /// Reçoit un message comme s'il venait d'un appareil.
    void injectMessage(const MidiMessage& message);
    /// Pendant un export, ce qui vient de la salle n'entre pas dans le film. Notes tenues et boutons restent suivis.
    void setDeaf(bool deaf) { if (mDeaf && !deaf) ++mSilences; mDeaf = deaf; }
    /// Combien de fois l'écoute a repris : un nœud qui a manqué des messages relit l'état des notes et des boutons.
    unsigned getSilences() const { return mSilences; }
    /// Écrit chaque message reçu dans le journal.
    void setMonitor(bool on) { mMonitor = on; }

    // ── Envoi ───────────────────────────────────────────────────────────
    /// Envoie un message ; la sortie s'ouvre au premier.
    void sendMessage(int outputId, uint8_t status, uint8_t data1, uint8_t data2);

    // ── Dernier état reçu, canaux 1 à 16 ; 0 : tous ─────────────────────
    /// Dernière valeur d'un contrôle, de 0 à 1 ; 0 s'il n'a jamais bougé.
    float getLastCCValue(int channel, int cc) const;
    bool isNoteDown(int channel, int note) const { return getNoteVelocity(channel, note) > 0.0f; }
    /// Force de la note tenue, de 0 à 1 ; 0 si elle est relâchée.
    float getNoteVelocity(int channel, int note) const;
    /// Dit si l'horloge reçue est en lecture : dernier départ ou arrêt entendu.
    bool isPlaying() const { std::lock_guard<std::mutex> lock(mMutex); return mPlaying; }

private:
    struct Device {
        std::string name;
        int port = -1;                  // numéro du moment, -1 si débranché
        int twins = 0;                  // ports de même nom
        bool lost = false;              // débranché depuis l'ouverture, ou confondu avec un jumeau
    };
    struct Input : Device {
        std::shared_ptr<void> opened;
        bool wanted = false;            // à ouvrir dès qu'il est là
        std::chrono::steady_clock::time_point next{};   // refusé, souvent déjà pris par un autre programme : on redemande
    };
    struct Output : Device {
        std::shared_ptr<MidiDriver::Output> opened;
        bool refused = false;           // on ne redemande pas à chaque message
    };
    struct Note {
        float velocity = 0.0f;
        int device = -1;
    };
    struct Control {
        float value = 0.0f;
        unsigned long when = 0;         // rang du message ; 0 : jamais bougé
    };

    template <class D> static std::vector<std::string> present(const std::vector<D>& devices) {
        std::vector<std::string> names;
        for (const auto& device : devices)
            if (device.port >= 0) names.push_back(device.name);
        return names;
    }
    /// Rapproche les appareils connus des ports du moment. Vrai si quelque chose a changé.
    template <class D> static bool match(std::vector<D>& devices, std::vector<std::string> ports);
    void scan();
    void open(int id);
    void close(Input& input);
    void receive(const MidiMessage& message);

    std::unique_ptr<MidiDriver> mDriver;
    std::vector<Input> mInputs;
    std::vector<Output> mOutputs;
    bool mOpenNew = false;
    bool mMonitor = false;
    bool mDeaf = false;
    unsigned mSilences = 0;
    std::chrono::steady_clock::time_point mNextScan;
    std::vector<MidiMessage> mMessages;

    mutable std::mutex mMutex;          // ce que partage le fil du pilote
    std::vector<MidiMessage> mReceived;
    std::vector<Control> mControls;     // 16 canaux × 128
    std::vector<Note> mNotes;           // 16 canaux × 128
    unsigned long mControlCount = 0;
    bool mPlaying = false;

    static MidiDeviceManager* sInstance;
};

} // namespace bbfx
