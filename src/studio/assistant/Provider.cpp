#include "Provider.h"
#include "Programs.h"
#include "../../core/Language.h"
#include "../../core/LeftRunning.h"
#include "../../core/PlainText.h"

#include <algorithm>
#include <cctype>
#include <future>
#include <initializer_list>
#include <optional>
#include <tuple>
#include <utility>

namespace bbfx::assistant {

using nlohmann::json;
using Kind = Signal::Kind;

std::string providerName(const std::string& provider) {
    if (provider == kClaude) return "Claude Code";
    if (provider == kCodex) return "Codex";
    return provider == kTrial ? tr("Trial answers") : tr("Online service");
}

// ── Lire ce qu'ils écrivent ──

static std::string word(const json& from, const char* name) {
    if (!from.is_object()) return {};
    const auto at = from.find(name);
    return at != from.end() && at->is_string() ? at->get<std::string>() : std::string();
}

static long long number(const json& from, const char* name) {
    if (!from.is_object()) return 0;
    const auto at = from.find(name);
    return at != from.end() && at->is_number() ? at->get<long long>() : 0;
}

static const json& part(const json& from, const char* name) {
    static const json kNothing;
    if (!from.is_object()) return kNothing;
    const auto at = from.find(name);
    return at == from.end() ? kNothing : *at;
}

std::vector<Signal> Reader::read(const std::string& line) {
    const auto said = json::parse(line, nullptr, false);
    if (!said.is_object()) return {};
    return mProvider == kClaude ? claude(said) : codex(said);
}

std::vector<Signal> Reader::claude(const json& said) {
    std::vector<Signal> out;
    const auto type = word(said, "type");
    if (type == "system") {
        if (const auto id = word(said, "session_id"); !id.empty()) out.push_back({Kind::Session, id});
    } else if (type == "stream_event") {
        const auto& event = part(said, "event");
        const auto what = word(event, "type");
        if (what == "message_start") {
            mPieces = false;
            out.push_back({Kind::Block, {}});
        } else if (what == "content_block_delta" && word(part(event, "delta"), "type") == "text_delta") {
            mPieces = true;
            out.push_back({Kind::Text, word(part(event, "delta"), "text")});
        }
    } else if (type == "assistant") {
        // Le message entier : son texte ne compte que s'il n'est pas déjà venu par morceaux.
        if (!mPieces) {
            out.push_back({Kind::Block, {}});
            for (const auto& block : part(part(said, "message"), "content"))
                if (word(block, "type") == "text") out.push_back({Kind::Text, word(block, "text")});
        }
        mPieces = false;
    } else if (type == "result") {
        if (const auto id = word(said, "session_id"); !id.empty()) out.push_back({Kind::Session, id});
        if (const auto& usage = part(said, "usage"); usage.is_object())
            out.push_back({Kind::Tokens, {}, number(usage, "input_tokens") + number(usage, "cache_read_input_tokens") + number(usage, "cache_creation_input_tokens"), number(usage, "output_tokens")});
        const auto how = word(said, "subtype"), result = word(said, "result");
        const auto& failed = part(said, "is_error");
        if ((failed.is_boolean() && failed.get<bool>()) || (!how.empty() && how != "success")) out.push_back({Kind::Error, result.empty() ? how : result});
        else out.push_back({Kind::Done, {}});
    }
    return out;
}

std::vector<Signal> Reader::codex(const json& said) {
    std::vector<Signal> out;
    const auto message = [&out](const std::string& text) {
        if (text.empty()) return;
        out.push_back({Kind::Block, {}});
        out.push_back({Kind::Text, text});
    };
    const auto session = [&out](const json& from) {
        auto id = word(from, "thread_id");
        if (id.empty()) id = word(from, "session_id");
        if (!id.empty()) out.push_back({Kind::Session, id});
    };
    const auto type = word(said, "type");
    if (type == "thread.started" || type == "session.created") session(said);
    else if (type == "item.completed") {
        const auto& item = part(said, "item");
        auto what = word(item, "type");
        if (what.empty()) what = word(item, "item_type");
        if (what == "agent_message" || what == "assistant_message") message(word(item, "text"));
        else if (what == "error") out.push_back({Kind::Error, word(item, "message")});
    } else if (type == "turn.completed") {
        const auto& usage = part(said, "usage");
        out.push_back({Kind::Tokens, {}, number(usage, "input_tokens"), number(usage, "output_tokens")});
        out.push_back({Kind::Done, {}});
    } else if (type == "turn.failed") {
        const auto why = word(part(said, "error"), "message");
        out.push_back({Kind::Error, why.empty() ? part(said, "error").dump() : why});
    } else if (type == "error") {
        const auto why = word(said, "message");
        out.push_back({Kind::Error, why.empty() ? said.dump() : why});
    } else if (const auto& old = part(said, "msg"); old.is_object()) {
        // La forme des versions d'avant.
        const auto what = word(old, "type");
        if (what == "session_configured") session(old);
        else if (what == "agent_message") message(word(old, "message"));
        else if (what == "error" || what == "stream_error") out.push_back({Kind::Error, word(old, "message")});
        else if (what == "task_complete") out.push_back({Kind::Done, {}});
    }
    return out;
}

// ── Un programme du PC ──

namespace {

class ProgramAnswering final : public Answering {
public:
    ProgramAnswering(const std::string& provider, Question question) : mReader(provider), mProvider(provider) {
        mPreparing = std::async(std::launch::async, [provider, question = std::move(question)]() mutable {
            const auto program = findProgram(provider, question.program);
            if (program.empty()) throw std::runtime_error("not installed");
            std::tie(question.model, question.effort) = wantedModel(provider, modelsOf(provider), question.model, question.effort);
            return commandFor(provider, program, question);
        });
    }
    ~ProgramAnswering() override { leaveRunning(mPreparing); }

    std::vector<Signal> read() override {
        std::vector<Signal> out;
        if (mPreparing.valid()) {
            if (!isOver(mPreparing)) return out;
            try {
                auto launch = mPreparing.get();
                if (mStopped) mOver = true;
                else mChild = std::make_unique<ChildProgram>(std::move(launch));
            } catch (const std::exception& e) {
                mOver = true;
                if (!mStopped) out.push_back({Kind::Error, e.what()});
            }
            return out;
        }
        if (!mChild || mOver) return out;
        // Un programme bavard ne retient pas l'image : la suite se lit à la prochaine.
        for (int i = 0; i < 200; ++i) {
            const auto line = mChild->line();
            if (!line) break;
            for (auto& one : mReader.read(*line)) {
                if (one.kind == Kind::Error) mWarning = one.text;      // il continue parfois après ; seule la fin le dit
                else if (one.kind == Kind::Done) mDone = true;
                else out.push_back(std::move(one));
            }
        }
        if (!mChild->over()) return out;
        mOver = true;
        if (mStopped) return out;
        if (mDone) out.push_back({Kind::Done, {}});
        else out.push_back({Kind::Error, !mWarning.empty() ? mWarning : !mChild->failure().empty() ? mChild->failure() : lastMessage()});
        return out;
    }

    void stop() override {
        mStopped = true;
        if (mChild) mChild->stop();
    }
    bool over() const override { return mOver; }

private:
    /// La dernière ligne de ses messages, ou son code de fin.
    std::string lastMessage() const {
        auto text = mChild->messages();
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
        if (const auto line = text.rfind('\n'); line != std::string::npos) text.erase(0, line + 1);
        return text.empty() ? mProvider + " ended with code " + std::to_string(mChild->code()) : text;
    }

    Reader mReader;
    std::string mProvider, mWarning;
    std::future<ChildProgram::Launch> mPreparing;
    std::unique_ptr<ChildProgram> mChild;
    bool mStopped = false, mDone = false, mOver = false;
};

// ── Des réponses écrites d'avance ──

class TrialAnswering final : public Answering {
public:
    TrialAnswering(std::deque<TrialStep> steps, std::string session, CallTool call, std::vector<std::string>* heard)
        : mSteps(std::move(steps)), mSession(std::move(session)), mCall(std::move(call)), mHeard(heard) {}

    std::vector<Signal> read() override {
        std::vector<Signal> out;
        if (mOver) return out;
        if (!mStarted) {
            mStarted = true;
            return {{Kind::Session, mSession}, {Kind::Block, {}}};
        }
        if (mWaiting && !*mWaiting) return out;
        if (mWaiting) mWaiting.reset(), out.push_back({Kind::Block, {}});
        if (mSteps.empty()) {
            mOver = true;
            out.push_back({Kind::Tokens, {}, 120, 34});
            out.push_back({Kind::Done, {}});
            return out;
        }
        auto& step = mSteps.front();
        switch (step.kind) {
            case TrialStep::Kind::Say: {
                // Quelques lettres par image, comme un modèle qui écrit.
                std::size_t most = std::min<std::size_t>(step.text.size(), 24);
                while (most < step.text.size() && (static_cast<unsigned char>(step.text[most]) & 0xC0) == 0x80) ++most;
                out.push_back({Kind::Text, step.text.substr(0, most)});
                step.text.erase(0, most);
                if (!step.text.empty()) return out;
                break;
            }
            case TrialStep::Kind::Wait:
                if (--step.frames > 0) return out;
                break;
            case TrialStep::Kind::Tool: {
                mWaiting = std::make_shared<bool>(false);
                mCall(step.text, step.args, [done = mWaiting, heard = mHeard](Reply reply) {
                    if (heard) heard->push_back((reply.ok ? "" : reply.code + ": ") + reply.text);
                    *done = true;
                });
                break;
            }
            case TrialStep::Kind::Fail:
                mOver = true;
                out.push_back({Kind::Error, step.text});
                return out;
        }
        mSteps.pop_front();
        return out;
    }
    void stop() override { mOver = true; }
    bool over() const override { return mOver; }

private:
    std::deque<TrialStep> mSteps;
    std::string mSession;
    CallTool mCall;
    std::vector<std::string>* mHeard;
    std::shared_ptr<bool> mWaiting;
    bool mStarted = false, mOver = false;
};

} // namespace

std::unique_ptr<Answering> askProgram(const std::string& provider, Question question) { return std::make_unique<ProgramAnswering>(provider, std::move(question)); }

std::unique_ptr<Answering> askTrial(std::deque<TrialStep> steps, std::string session, CallTool call, std::vector<std::string>* heard) {
    return std::make_unique<TrialAnswering>(std::move(steps), std::move(session), std::move(call), heard);
}

// ── Dire ce qui ne va pas ──

Trouble explained(const std::string& provider, const std::string& raw) {
    using What = Trouble::Kind;
    std::string low = raw;
    std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const auto has = [&low](std::initializer_list<const char*> words) { return std::any_of(words.begin(), words.end(), [&](const char* one) { return low.find(one) != std::string::npos; }); };
    const auto name = providerName(provider);
    const bool service = provider == kService;
    if (has({"its own tools cannot be switched off"}))
        return {What::Unsafe, tr("BBFx did not start Codex: this version does not say how to switch off its own tools, and it could then run commands on this PC. Update Codex, or choose Claude Code in Settings, Assistant.")};
    if (has({"gave no answer in time"}))
        return {What::Other, trWith("{} did not answer in time: this PC is probably overloaded. Close what you do not need, then try again.", name)};
    if (service && has({"unsafe address"})) return {What::Unsafe, tr("This address is not protected: it has to begin with https://, unless it is a program of this PC. Correct it in Settings, Assistant.")};
    if (service && has({"support tool", "tool use", "tools is not supported", "tools are not supported", "function calling"}))
        return {What::Model, tr("This model cannot use tools, and the assistant needs them. Choose another one in Settings, Assistant.")};
    if (has({"model_not_found", "model is not supported", "not supported when using codex", "model not found", "invalid model", "does not exist or you do not have access"}))
        return {What::Model, provider == kCodex ? std::string(tr("Codex refuses this model: your subscription or this version of Codex does not have it. Update Codex, or choose another model in Settings, Assistant."))
                                                : trWith("{} refuses this model. Choose another one in Settings, Assistant.", name)};
    // « You've hit your session limit », « … weekly limit », « … Opus limit » : le mot du milieu change.
    const auto hit = low.find("hit your");
    if (has({"usage limit", "rate limit", "limit reached", "quota", "429", "too many requests"}) || (hit != std::string::npos && low.find("limit", hit) != std::string::npos))
        return {What::Quota, service ? std::string(tr("The online service says the limit of your account is reached. Try again later, or check your account.")) : trWith("The limit of your {} subscription is reached for now. Try again later.", name)};
    if (has({"not logged in", "please run /login", "unauthorized", "401", "authentication", "login required", "invalid api key", "incorrect api key", "invalid_api_key"}))
        return {What::Login, provider == kCodex ? tr("Codex is not signed in any more: run \"codex login\" in a terminal, then try again.")
                           : service            ? tr("The online service refuses your key. Check it in Settings, Assistant.")
                                                : tr("Claude Code is not signed in any more: run \"claude\" in a terminal, type /login, then try again.")};
    if (has({"not installed", "cannot find", "no such file", "enoent", "os error 2", "file specified"}) && !service)
        return {What::Missing, trWith("{} was not found on this PC. Install it, or show where it is in Settings, Assistant.", name)};
    if (has({"stopped before its end"})) return {What::Offline, trWith("{} stopped in the middle of its answer: check the Internet connection of this PC, then try again.", name)};
    if (has({"network", "connection", "connect", "timed out", "timeout", "econn", "dns", "socket", "resolve host", "enotfound"}))
        return {What::Offline, trWith("{} cannot be reached: check the Internet connection of this PC, then try again.", name)};
    return {What::Other, trWith("{} stopped with an error: {}", name, beginningOf(raw, 400))};
}

} // namespace bbfx::assistant
