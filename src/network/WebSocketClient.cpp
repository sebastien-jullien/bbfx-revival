#include "network/WebSocketClient.h"

#include <memory>

namespace bbfx {

namespace {

class UnsupportedConnection : public WebSocketConnection {
public:
    explicit UnsupportedConnection(std::string reason)
        : mReason(std::move(reason)) {}

    bool isSupported() const override { return false; }
    const std::string& lastError() const override { return mReason; }
    bool send(const std::string&) override { return false; }
    bool sendBinary(const std::string&) override { return false; }
    void close(int, const std::string&) override {}

private:
    std::string mReason;
};

} // anonymous

WebSocketClient& WebSocketClient::instance() {
    static WebSocketClient inst;
    return inst;
}

std::shared_ptr<WebSocketConnection>
WebSocketClient::connect(const std::string& url, WebSocketCallbacks cbs) {
    const bool known = url.starts_with("ws://") || url.starts_with("wss://");
    std::string msg = known ? "WebSocket is not included in this version of BBFx. Use bbfx.http or bbfx.osc."
                            : "The address must start with ws:// or wss://: " + url;
    if (cbs.onError) cbs.onError(msg);
    return std::make_shared<UnsupportedConnection>(std::move(msg));
}

} // namespace bbfx
