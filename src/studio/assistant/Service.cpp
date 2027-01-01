#include "Service.h"
#include "Catalogue.h"
#include "../../core/Language.h"
#include "../../core/PlainText.h"
#include "../../network/HttpStream.h"
#include "../../network/Secret.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>

namespace bbfx::assistant {

using nlohmann::json;
using Kind = Signal::Kind;

static constexpr int kMostRounds = 100;                             // un modèle qui demanderait des outils sans fin
static constexpr std::size_t kLongestPlain = 1u << 20;               // une réponse qui n'arrive pas par morceaux

static bool contains(std::string text, std::initializer_list<const char*> words) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return std::any_of(words.begin(), words.end(), [&](const char* one) { return text.find(one) != std::string::npos; });
}

class ServiceAnswering final : public Answering {
public:
    ServiceAnswering(ServiceAccess access, Question question, CallTool call) : mAccess(std::move(access)), mModel(std::move(question.model)), mCall(std::move(call)) {
        while (mAccess.address.ends_with('/')) mAccess.address.pop_back();
        mMessages = json::array({{{"role", "system"}, {"content", std::move(question.guide)}}, {{"role", "user"}, {"content", std::move(question.text)}}});
        for (const auto& tool : tools())
            mTools.push_back({{"type", "function"}, {"function", {{"name", tool.name}, {"description", tool.description}, {"parameters", tool.schema}}}});
    }

    std::vector<Signal> read() override {
        std::vector<Signal> out;
        if (mOver) return out;
        if (mStopped) {
            mOver = !mStream || mStream->over();
            while (mStream && mStream->line()) {}
            return out;
        }
        if (mWaiting) {                                             // un outil travaille, ou une carte attend l'utilisateur
            if (!mWaiting->given) return out;
            keepReply(*mWaiting);
            mWaiting.reset();
            callNext();
            return out;
        }
        if (!mStream) {
            if (!isSafeAddress(mAccess.address)) return end(out, "unsafe address");
            ask();
            out.push_back({Kind::Block, {}});
            return out;
        }
        for (int i = 0; i < 200; ++i) {
            const auto line = mStream->line();
            if (!line) break;
            take(*line, out);
        }
        if (mStream->over()) finishRound(out);
        return out;
    }

    void stop() override {
        mStopped = true;
        if (mStream) mStream->stop();
    }
    bool over() const override { return mOver; }

private:
    struct Asked { std::string id, name, args; json extra; };
    struct Waiting { bool given = false; Reply reply; Asked asked; };

    std::vector<Signal>& end(std::vector<Signal>& out, const std::string& error) {
        mOver = true;
        if (error.empty()) out.push_back({Kind::Done, {}});
        else out.push_back({Kind::Error, error});
        return out;
    }

    void ask() {
        ++mRounds;
        mText.clear();
        mRaw.clear();
        mAsked.clear();
        mDetails = json::array();
        mEnded = false;
        json body{{"messages", mMessages}, {"tools", mTools}, {"stream", true}, {"stream_options", {{"include_usage", true}}}};
        if (!mModel.empty()) body["model"] = mModel;
        std::map<std::string, std::string> headers{{"Content-Type", "application/json"}, {"Accept", "text/event-stream"}};
        if (!mAccess.key.empty()) headers["Authorization"] = "Bearer " + mAccess.key;
        mStream = std::make_unique<HttpStream>(mAccess.address + "/chat/completions", body.dump(-1, ' ', false, json::error_handler_t::replace), std::move(headers));
    }

    void take(const std::string& line, std::vector<Signal>& out) {
        // « : » ouvre un commentaire, envoyé pour garder la liaison ouverte (OpenRouter) ; ces trois champs ne portent rien pour nous.
        for (const char* other : {":", "event:", "id:", "retry:"})
            if (line.starts_with(other)) return;
        if (!line.starts_with("data:")) {                           // une erreur, ou une réponse d'un bloc, vient en JSON ordinaire
            if (mRaw.size() < kLongestPlain) mRaw += line;
            return;
        }
        const auto said = json::parse(line.substr(5), nullptr, false);
        if (said.is_object()) hear(said, out);
        else if (line.find("[DONE]") != std::string::npos) mEnded = true;
    }

    /// Un morceau de la réponse, ou la réponse entière d'un service qui n'écrit pas au fur et à mesure.
    void hear(const json& said, std::vector<Signal>& out) {
        if (const auto error = said.find("error"); error != said.end() && !error->is_null()) mRaw = said.dump();
        if (const auto usage = said.find("usage"); usage != said.end() && usage->is_object()) out.push_back({Kind::Tokens, {}, number(*usage, "prompt_tokens"), number(*usage, "completion_tokens")});
        const auto choices = said.find("choices");
        if (choices == said.end() || !choices->is_array() || choices->empty() || !choices->front().is_object()) return;
        const auto& choice = choices->front();
        if (const auto why = choice.find("finish_reason"); why != choice.end() && why->is_string()) mEnded = true;
        const auto part = choice.contains("delta") ? choice.find("delta") : choice.find("message");
        if (part == choice.end() || !part->is_object()) return;
        if (const auto text = part->find("content"); text != part->end() && text->is_string() && !text->get_ref<const std::string&>().empty()) {
            mText += text->get<std::string>();
            out.push_back({Kind::Text, text->get<std::string>()});
        }
        // Un outil arrive en morceaux : son nom d'abord, puis ses arguments, lettre après lettre.
        if (const auto calls = part->find("tool_calls"); calls != part->end() && calls->is_array())
            for (const auto& one : *calls) {
                if (!one.is_object()) continue;
                const auto at = static_cast<std::size_t>(std::clamp<long long>(one.contains("index") ? number(one, "index") : static_cast<long long>(mAsked.size()), 0, 63));
                if (mAsked.size() <= at) mAsked.resize(at + 1);
                auto& asked = mAsked[at];
                if (const auto id = one.find("id"); id != one.end() && id->is_string()) asked.id = id->get<std::string>();
                if (const auto what = one.find("function"); what != one.end() && what->is_object()) {
                    if (const auto name = what->find("name"); name != what->end() && name->is_string()) asked.name += name->get<std::string>();
                    if (const auto args = what->find("arguments"); args != what->end() && args->is_string()) asked.args += args->get<std::string>();
                }
                // Gemini signe ce qu'il demande (`extra_content`) et refuse la suite si sa signature ne revient pas.
                if (const auto extra = one.find("extra_content"); extra != one.end() && extra->is_object()) asked.extra = *extra;
            }
        // OpenRouter attend de même, tels quels, les détails de la réflexion du modèle.
        if (const auto details = part->find("reasoning_details"); details != part->end() && details->is_array())
            for (const auto& one : *details) mDetails.push_back(one);
    }

    void finishRound(std::vector<Signal>& out) {
        const int status = mStream->status();
        const auto broken = mStream->error();
        mStream.reset();
        if (status == 200 && !mRaw.empty())
            if (const auto whole = json::parse(mRaw, nullptr, false); whole.is_object() && whole.contains("choices")) {
                mRaw.clear();                                       // `hear` l'y remet si c'est une erreur
                hear(whole, out);
            }
        if (const auto why = status == 200 && mRaw.empty() ? std::string() : reason(status, broken); !why.empty()) {
            // Un modèle qui ne voit pas : la même demande, sans les photos.
            if (mPictures && contains(why, {"image", "vision", "multimodal"})) {
                for (auto& message : mMessages)
                    if (message["content"].is_array()) message["content"] = "[This model cannot read pictures. Use measure instead of picture.]";
                mPictures = false;
                mBlind = true;
                out.push_back({Kind::Note, tr("This model cannot look at pictures: the assistant goes on without them.")});
                ask();
                return;
            }
            end(out, why);
            return;
        }
        if (!broken.empty() || !mEnded) return void(end(out, "stopped before its end: " + broken));
        std::erase_if(mAsked, [](const Asked& one) { return one.name.empty(); });
        if (mAsked.empty()) return void(end(out, {}));
        if (mRounds >= kMostRounds) return void(end(out, "too many tools in one answer"));
        json calls = json::array();
        for (std::size_t i = 0; i < mAsked.size(); ++i) {
            auto& one = mAsked[i];
            if (one.id.empty()) one.id = "call_" + std::to_string(mRounds) + "_" + std::to_string(i);
            calls.push_back({{"id", one.id}, {"type", "function"}, {"function", {{"name", one.name}, {"arguments", one.args.empty() ? "{}" : one.args}}}});
            if (!one.extra.is_null()) calls.back()["extra_content"] = one.extra;
        }
        json message{{"role", "assistant"}, {"content", mText.empty() ? json() : json(mText)}, {"tool_calls", std::move(calls)}};
        if (!mDetails.empty()) message["reasoning_details"] = std::move(mDetails);
        mMessages.push_back(std::move(message));
        mNext = 0;
        callNext();
    }

    /// Les outils passent l'un après l'autre, dans l'ordre demandé ; la suite est ensuite demandée au modèle.
    void callNext() {
        if (mNext >= mAsked.size()) {
            for (auto& one : std::exchange(mShown, {})) mMessages.push_back(std::move(one));
            ask();
            return;
        }
        const auto asked = mAsked[mNext++];
        mWaiting = std::make_shared<Waiting>();
        mWaiting->asked = asked;
        const auto args = asked.args.empty() ? json::object() : json::parse(asked.args, nullptr, false);
        if (args.is_discarded()) {
            mWaiting->reply = Reply::refused("invalid", "The arguments are not valid JSON.");
            mWaiting->given = true;
            return;
        }
        mCall(asked.name, args, [waiting = mWaiting](Reply reply) {
            waiting->reply = std::move(reply);
            waiting->given = true;
        });
    }

    void keepReply(const Waiting& one) {
        const auto& reply = one.reply;
        mMessages.push_back({{"role", "tool"}, {"tool_call_id", one.asked.id}, {"content", (reply.ok ? "" : reply.code + ": ") + reply.text + (mBlind && !reply.picture.empty() ? "\n[This model cannot read pictures. Use measure instead.]" : "")}});
        if (reply.picture.empty()) return;
        // La réponse d'un outil n'est que du texte : la photo suit, comme un message.
        const auto file = mAccess.pictures / std::filesystem::path(reply.picture).filename();
        std::ifstream in(file, std::ios::binary);
        const std::string bytes(std::istreambuf_iterator<char>(in), {});
        in.close();
        std::error_code ec;
        std::filesystem::remove(file, ec);                      // elle part avec la question suivante : elle n'a plus à rester ici
        if (mBlind || bytes.empty()) return;
        const auto kind = reply.picture.ends_with(".png") ? "image/png" : "image/jpeg";
        mShown.push_back({{"role", "user"}, {"content", json::array({{{"type", "text"}, {"text", "[Given by BBFx: the picture asked for with " + one.asked.name + "]"}},
                                                                     {{"type", "image_url"}, {"image_url", {{"url", std::string("data:") + kind + ";base64," + secret::base64(bytes)}}}}})}});
        mPictures = true;
    }

    /// Ce que le service reproche ; vide si ce qu'il a dit en plus n'était pas une erreur.
    std::string reason(int status, const std::string& broken) const {
        if (status == 0) return "connection: " + (broken.empty() ? std::string("no answer") : broken);
        const auto said = json::parse(mRaw, nullptr, false);
        std::string text;
        if (const json one = said.is_array() && !said.empty() ? said.front() : said; one.is_object()) {
            const auto error = one.find("error");
            if (error != one.end() && error->is_string()) text = error->get<std::string>();
            else if (error != one.end() && error->is_object()) {
                if (const auto why = error->find("message"); why != error->end() && why->is_string()) text = why->get<std::string>();
                if (const auto code = error->find("code"); code != error->end() && code->is_string()) text += " (" + code->get<std::string>() + ")";
            }
            if (text.empty() && one.contains("message") && one["message"].is_string()) text = one["message"].get<std::string>();
        }
        if (text.empty() && status == 200) return {};
        return "status " + std::to_string(status) + ": " + (text.empty() ? beginningOf(mRaw, 300) : text);
    }

    static long long number(const json& from, const char* name) {
        const auto at = from.find(name);
        return at != from.end() && at->is_number_integer() ? at->get<long long>() : 0;
    }

    ServiceAccess mAccess;
    std::string mModel;
    CallTool mCall;
    json mMessages, mTools = json::array();
    std::unique_ptr<HttpStream> mStream;
    std::string mText, mRaw;
    std::vector<Asked> mAsked;
    json mDetails = json::array();
    std::size_t mNext = 0;
    std::vector<json> mShown;                   // photos à joindre une fois tous les outils répondus
    std::shared_ptr<Waiting> mWaiting;
    int mRounds = 0;
    bool mStopped = false, mOver = false, mEnded = false, mPictures = false, mBlind = false;
};

std::unique_ptr<Answering> askService(ServiceAccess access, Question question, CallTool call) {
    return std::make_unique<ServiceAnswering>(std::move(access), std::move(question), std::move(call));
}

} // namespace bbfx::assistant
