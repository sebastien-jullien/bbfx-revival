#pragma once

#include <deque>
#include <string>

namespace bbfx {

class CommandPort;
class SharedShow;

/// Fenêtre « Network » : jouer le même spectacle à plusieurs BBFx, et laisser d'autres PC envoyer
/// des commandes. Montre qui est connecté et permet de couper.
class NetworkPanel {
public:
    NetworkPanel(SharedShow& show, CommandPort& port) : mShow(show), mPort(port) {}
    void render(bool* open);
    /// Une ligne du journal montré en bas.
    void note(const std::string& text);
    const std::deque<std::string>& getNotes() const { return mNotes; }

private:
    void renderAlone();
    void renderLeader();
    void renderFollower();
    void renderCommands();

    SharedShow& mShow;
    CommandPort& mPort;
    std::string mCode, mAddress, mPassword, mName;
    std::deque<std::string> mNotes;
    bool mNamed = false, mLooking = false;
};

} // namespace bbfx
