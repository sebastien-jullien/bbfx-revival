#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <sol/sol.hpp>

namespace bbfx {

/// L'Art-Net vu par Lua et par les nœuds d'avant la 3.9. La réception elle-même est dans `light::DmxReceiver`,
/// commune à tous ; ici, les fonctions Lua prévenues de ce qui arrive.
class ArtnetInput {
public:
    static ArtnetInput& instance();

    static constexpr int ARTNET_PORT = 6454;
    /// Un univers Art-Net s'écrit sur 15 bits.
    static constexpr int kLastUniverse = 32767;

    /// Écoute tous les univers qui arrivent. Faux si l'écoute est coupée sur ce PC (BBFX_DMX=off).
    bool start();
    void stop();
    bool isRunning() const { return mRunning; }

    /// Appelle les fonctions Lua, une fois par image et par univers qui a reçu quelque chose.
    void tick();

    /// Les 512 valeurs d'un univers ; zéro tant que personne n'envoie.
    std::array<uint8_t, 512> channels(int universe) const;

    /// Prévient une fonction Lua de ce qui arrive sur un univers. Le numéro rendu sert à `off`.
    int on(int universe, sol::main_function cb);
    void off(int handle);
    void clearCallbacks() { mCallbacks.clear(); mSeen.clear(); }

    /// Un paquet UDP quelconque vers cette adresse. Faux si elle est illisible ou si rien n'est parti.
    static bool sendRaw(const std::string& ip, int port, const std::vector<uint8_t>& data);

    /// Un paquet ArtDMX, tel qu'il partirait.
    static std::vector<uint8_t> buildDmxPacket(int universe, const std::vector<uint8_t>& data, uint8_t sequence);

private:
    ArtnetInput() = default;
    struct Callback { int handle, universe; sol::main_function cb; };

    bool mRunning = false;
    std::vector<Callback> mCallbacks;
    std::unordered_map<int, std::uint64_t> mSeen;   // trames déjà annoncées, par univers
    int mNextHandle = 1;
};

} // namespace bbfx
