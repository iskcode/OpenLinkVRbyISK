#pragma once

#include <d3d12.h>
#include <vector>
#include <memory>
#include "../../include/nvenc/nvEncodeAPI.h"

class NvEncD3D12 {
public:
    NvEncD3D12();
    ~NvEncD3D12();

    bool Initialize(ID3D12Device* device, ID3D12CommandQueue* commandQueue, 
                    uint32_t width, uint32_t height, uint32_t fps, 
                    uint32_t bitrateMbps, bool useHevc);
    
    bool RegisterResource(ID3D12Resource* d3d12Resource, uint32_t index);
    bool EncodeFrame(uint32_t resourceIndex, uint64_t frameIndex, 
                     std::vector<uint8_t>& outBitstream, bool forceKeyframe = false);
    void Shutdown();

    bool IsInitialized() const { return m_initialized; }
    uint32_t GetWidth() const { return m_width; }
    uint32_t GetHeight() const { return m_height; }

private:
    bool LoadNvEncApi();

    HMODULE m_hNvEncDll = nullptr;
    NV_ENCODE_API_FUNCTION_LIST m_nvEnc = {};
    void* m_encoder = nullptr;

    ID3D12Device* m_device = nullptr;
    ID3D12CommandQueue* m_queue = nullptr;

    uint32_t m_width = 0;
    uint32_t m_height = 0;
    uint32_t m_fps = 90;
    uint32_t m_bitrateMbps = 200;
    bool m_useHevc = false;
    bool m_initialized = false;

    NV_ENC_OUTPUT_PTR m_bitstreamBuffer = nullptr;
    std::vector<NV_ENC_REGISTERED_PTR> m_registeredResources;
};
