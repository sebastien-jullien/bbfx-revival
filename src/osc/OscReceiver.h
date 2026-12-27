#pragma once

#include "OscMessage.h"
#include "../network/UdpServer.h"

#include <memory>
#include <string>
#include <vector>

namespace bbfx {

/// Messages OSC reçus sur un port. Un port ne s'ouvre qu'une fois : tous ses lecteurs, nœuds et
/// scripts, partagent le même récepteur et y trouvent les mêmes messages.
class OscReceiver {
public:
    /// Récepteur du port, ouvert au premier lecteur et fermé au départ du dernier.
    /// Rien si un autre programme tient le port.
    static std::shared_ptr<OscReceiver> open(int port);

    /// Messages arrivés depuis l'image précédente. À lire à chaque image : ce qui arrive pendant
    /// que personne n'écoute est perdu.
    std::vector<OscMessage>& messages();

    /// Adresses entendues depuis l'ouverture ; sur un port, ou sur tous.
    std::vector<std::string> addresses() const { return mServer.getDiscoveredAddresses(); }
    static std::vector<std::string> allAddresses();

private:
    UdpServer mServer;
    unsigned long mFrame = 0;
    std::vector<OscMessage> mMessages;
};

} // namespace bbfx
