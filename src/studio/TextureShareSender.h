#pragma once

#include <string>
#include <memory>

namespace bbfx {

/// Abstract interface for cross-platform GPU texture sharing.
///
/// Nothing is sent yet: SpoutTextureSender (Windows) and DmaBufTextureSender (Linux) only prepare
/// the sharing, so the factory gives a sender that refuses, and the interface says so.
class TextureShareSender {
public:
    virtual ~TextureShareSender() = default;

    /// Set the source name (must be called before init()).
    virtual void setName(const std::string& name) = 0;

    /// Initialise the sender. Returns true on success.
    virtual bool init(int width, int height) = 0;

    /// Send a GL texture to consumers. Returns true on success.
    virtual bool sendTexture(unsigned int glTextureId, int width, int height) = 0;

    /// Release the sender and free resources.
    virtual void release() = 0;

    /// Query whether the sender is currently initialised and ready to send.
    virtual bool isInitialised() const = 0;

    /// Get the source name.
    virtual const std::string& getName() const = 0;

    /// Human-readable backend name for UI display ("Spout", "DMA-BUF", "None").
    virtual const char* backendName() const = 0;
};

/// Factory: a sender whose init() returns false, as long as no backend sends anything.
std::unique_ptr<TextureShareSender> createTextureSender();

/// Name of the texture sharing section in the interface.
const char* getTextureShareLabel();

/// True once a backend really sends the picture.
bool isTextureShareAvailable();

} // namespace bbfx
