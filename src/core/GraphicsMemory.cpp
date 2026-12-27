#include "GraphicsMemory.h"

#ifdef _WIN32
#include <vector>
#include <dxgi1_4.h>
#include <wrl/client.h>
#endif

namespace bbfx {

#ifdef _WIN32
using Microsoft::WRL::ComPtr;

/// Les cartes du PC, relevées une fois.
static const std::vector<ComPtr<IDXGIAdapter3>>& adapters() {
    static const auto list = [] {
        std::vector<ComPtr<IDXGIAdapter3>> found;
        ComPtr<IDXGIFactory1> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return found;
        ComPtr<IDXGIAdapter1> adapter;
        for (UINT i = 0; factory->EnumAdapters1(i, &adapter) == S_OK; ++i)
            if (ComPtr<IDXGIAdapter3> known; SUCCEEDED(adapter.As(&known))) found.push_back(known);
        return found;
    }();
    return list;
}

std::optional<GraphicsMemory> graphicsMemory() {
    // BBFx dessine sur une seule carte : celle où il occupe quelque chose.
    std::optional<GraphicsMemory> best;
    for (const auto& adapter : adapters()) {
        DXGI_QUERY_VIDEO_MEMORY_INFO info{};
        if (FAILED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info))) continue;
        const GraphicsMemory now{static_cast<float>(info.CurrentUsage / 1048576.0), static_cast<float>(info.Budget / 1048576.0)};
        if (!best || now.used > best->used) best = now;
    }
    return best;
}
#else
std::optional<GraphicsMemory> graphicsMemory() { return {}; }
#endif

} // namespace bbfx
