#pragma once

// Official D3D12 FidelityFX scratch-sharing callbacks and debug pixel readback helper.

#include <d3d12.h>

#pragma warning(push, 0)
#include <api/include/dx12/ffx_api_dx12.h>
#include <api/include/ffx_api.h>
#pragma warning(pop)

#include <cstdint>
#include <string>

namespace evr::vkcore::fsr_dx12_util {

void initScratchPool(ID3D12Device* device);
void shutdownScratchPool();
bool isScratchSharedActive();

// Begins a per-context allocation scope so transient UAV scratch >= 32 MiB can be shared across eyes.
void beginContextCreateScope();

ffxReturnCode_t allocateResource(std::uint32_t effectId,
                                 D3D12_RESOURCE_STATES initialState,
                                 const D3D12_HEAP_PROPERTIES* heapProps,
                                 const D3D12_RESOURCE_DESC* desc,
                                 const FfxApiResourceDescription* ffxDesc,
                                 const D3D12_CLEAR_VALUE* clearVal,
                                 ID3D12Resource** outResource);

ffxReturnCode_t freeResource(std::uint32_t effectId, ID3D12Resource* resource);

bool debugReadbackRequested();
void logDebugReadbackR11(ID3D12Resource* readbackBuf);

bool createSharedTexture2D(ID3D12Device* device,
                           std::uint32_t width,
                           std::uint32_t height,
                           DXGI_FORMAT format,
                           ID3D12Resource** outResource,
                           HANDLE& outHandle);

bool createSharedFenceHandle(ID3D12Device* device, ID3D12Fence* fence, HANDLE& outHandle);

bool recordDebugReadbackCenterR11(ID3D12Device* device,
                                  ID3D12GraphicsCommandList* cmd,
                                  ID3D12Resource* srcOutput,
                                  std::uint32_t outW,
                                  std::uint32_t outH,
                                  ID3D12Resource** outReadback);

struct Dx12FfxDllApi {
    HMODULE mod = nullptr;
    PfnFfxCreateContext create = nullptr;
    PfnFfxDestroyContext destroy = nullptr;
    PfnFfxQuery query = nullptr;
    PfnFfxDispatch dispatch = nullptr;
    bool loaded() const { return mod && create && destroy && query && dispatch; }
};

bool loadDx12FfxLoader(const std::wstring& searchDir, Dx12FfxDllApi& outLoader);
bool canLocateDx12LoaderDll(const std::wstring& searchDir);

} // namespace evr::vkcore::fsr_dx12_util
