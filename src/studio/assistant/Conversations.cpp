#include "Conversations.h"
#include "Provider.h"
#include "../../core/Language.h"
#include "../../core/PlainText.h"
#include "../../core/UserPaths.h"
#include "../../network/Secret.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iostream>
#include <set>
#include <utility>

namespace bbfx::assistant {

namespace fs = std::filesystem;
using nlohmann::json;

static std::string now(const char* format) {
    const auto at = std::time(nullptr);
    char text[32] = {};
    std::strftime(text, sizeof(text), format, std::localtime(&at));
    return text;
}

/// Pour chercher : sans accents ni majuscules.
static std::string plain(const std::string& text) {
    auto out = withoutAccents(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

std::string Message::text() const {
    std::string out;
    for (const auto& one : pieces)
        if (one.kind == Piece::Kind::Text && !one.text.empty()) out += (out.empty() ? "" : "\n\n") + one.text;
    return out;
}

Conversation Conversations::fresh() {
    Conversation one;
    one.id = now("%Y-%m-%d-") + secret::hex(secret::random(4));
    return one;
}

fs::path Conversations::fileOf(const std::string& id) const {
    // L'identifiant vient parfois d'un fichier : il ne sort jamais du dossier.
    const bool plain = !id.empty() && std::all_of(id.begin(), id.end(), [](unsigned char c) { return std::isalnum(c) || c == '-'; });
    return plain ? mFolder / (id + ".json") : fs::path();
}

static json written(const Message& message) {
    json pieces = json::array();
    for (const auto& one : message.pieces) {
        json piece{{"kind", one.kind == Piece::Kind::Text ? "text" : one.kind == Piece::Kind::Tool ? "tool" : one.kind == Piece::Kind::Card ? "card" : "note"}, {"text", one.text}};
        if (!one.name.empty()) piece["tool"] = one.name;
        if (!one.detail.empty()) piece["detail"] = one.detail;
        if (one.state == Piece::State::Bad) piece["refused"] = true;
        pieces.push_back(std::move(piece));
    }
    json out{{"from", message.mine ? "user" : "assistant"}, {"at", message.at}, {"pieces", std::move(pieces)}};
    if (!message.provider.empty()) out["provider"] = message.provider;
    if (!message.model.empty()) out["model"] = message.model;
    if (!message.trouble.empty()) out["trouble"] = message.trouble;
    if (message.quota) out["quota"] = true;
    if (!message.group.empty()) out["group"] = message.group;
    if (message.sent || message.received) out["tokens"] = {message.sent, message.received};
    return out;
}

static Message readMessage(const json& from) {
    Message message;
    message.mine = from.value("from", "") == "user";
    message.at = from.value("at", "");
    message.provider = from.value("provider", "");
    message.model = from.value("model", "");
    message.trouble = from.value("trouble", "");
    message.quota = from.value("quota", false);
    message.group = from.value("group", "");
    if (const auto tokens = from.value("tokens", json::array()); tokens.size() == 2) message.sent = tokens[0], message.received = tokens[1];
    for (const auto& one : from.value("pieces", json::array())) {
        const auto kind = one.value("kind", "text");
        message.pieces.push_back({kind == "tool" ? Piece::Kind::Tool : kind == "card" ? Piece::Kind::Card : kind == "note" ? Piece::Kind::Note : Piece::Kind::Text, one.value("text", ""), one.value("tool", ""), one.value("detail", ""),
                                  one.value("refused", false) ? Piece::State::Bad : Piece::State::Good});
    }
    return message;
}

void Conversations::save(Conversation& conversation, bool dated) const {
    const auto file = fileOf(conversation.id);
    if (file.empty()) return;
    // Au millième : deux conversations de la même seconde gardent leur ordre.
    const auto thousandths = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() % 1000;
    if (dated || conversation.changed.empty()) conversation.changed = now("%Y-%m-%d %H:%M:%S.") + std::to_string(1000 + thousandths).substr(1);
    json messages = json::array();
    for (const auto& one : conversation.messages) messages.push_back(written(one));
    const json all{{"id", conversation.id}, {"title", conversation.title}, {"changed", conversation.changed}, {"pinned", conversation.pinned},
                   {"sessions", conversation.sessions}, {"known", conversation.known}, {"messages", std::move(messages)}};
    std::error_code ec;
    fs::create_directories(mFolder, ec);
    // Un texte venu d'ailleurs peut contenir un octet qui n'est pas de l'UTF-8 : il est remplacé, la conversation est gardée.
    if (!secret::writeForMeOnly(file, all.dump(1, ' ', false, json::error_handler_t::replace)))
        std::cerr << "[Assistant] This conversation cannot be saved: " << file.string() << std::endl;
}

std::optional<Conversation> Conversations::read(const std::string& id) const {
    std::ifstream in(fileOf(id), std::ios::binary);
    if (!in) return std::nullopt;
    try {
        const auto from = json::parse(in);
        Conversation one;
        one.id = id;
        one.title = from.value("title", "");
        one.changed = from.value("changed", "");
        one.pinned = from.value("pinned", false);
        one.sessions = from.value("sessions", std::map<std::string, std::string>());
        one.known = from.value("known", std::map<std::string, std::size_t>());
        for (const auto& message : from.value("messages", json::array())) one.messages.push_back(readMessage(message));
        return one;
    } catch (const std::exception& e) {
        std::cerr << "[Assistant] " << id << ": " << e.what() << std::endl;
        return std::nullopt;
    }
}

void Conversations::remove(const std::string& id) const {
    std::error_code ec;
    if (const auto file = fileOf(id); !file.empty()) fs::remove(file, ec);
}

std::vector<Conversations::Line> Conversations::list(const std::string& asked) const {
    std::vector<Line> lines;
    std::set<std::string> here;
    const auto wanted = plain(asked);
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(mFolder, ec)) {
        if (entry.path().extension() != ".json") continue;
        const auto id = entry.path().stem().string();
        std::error_code unread;
        const auto at = entry.last_write_time(unread);
        auto known = mKnown.find(id);
        if (known == mKnown.end() || known->second.at != at) {
            const auto one = read(id);
            if (!one) continue;
            auto words = plain(one->title);
            for (const auto& message : one->messages) words += '\n' + plain(message.text());
            known = mKnown.insert_or_assign(id, Known{at, {one->id, one->title, one->changed, one->pinned}, std::move(words)}).first;
        }
        here.insert(id);
        if (known->second.words.find(wanted) != std::string::npos) lines.push_back(known->second.line);
    }
    std::erase_if(mKnown, [&](const auto& one) { return !here.contains(one.first); });
    std::sort(lines.begin(), lines.end(), [](const Line& a, const Line& b) { return a.pinned != b.pinned ? a.pinned : a.changed != b.changed ? a.changed > b.changed : a.id < b.id; });
    return lines;
}

std::string Conversations::markdown(const Conversation& conversation) {
    std::string out = "# " + conversation.title + "\n";
    for (const auto& message : conversation.messages) {
        out += "\n## " + (message.mine ? std::string(tr("You")) : providerName(message.provider)) + " (" + message.at + ")\n";
        for (const auto& piece : message.pieces) {
            if (piece.kind == Piece::Kind::Text) out += "\n" + piece.text + "\n";
            else out += "\n*" + piece.text + (piece.state == Piece::State::Bad ? std::string(" : ") + tr("refused") : "") + "*\n";
        }
        if (!message.trouble.empty()) out += "\n> " + message.trouble + "\n";
    }
    return out;
}

} // namespace bbfx::assistant
