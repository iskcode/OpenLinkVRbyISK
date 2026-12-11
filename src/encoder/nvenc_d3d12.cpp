#include "nvenc_d3d12.h"
#include <iostream>

NvEncD3D12::NvEncD3D12() {
    memset(&m_nvEnc, 0, sizeof(m_nvEnc));
}

NvEncD3D12::~NvEncD3D12() {
    Shutdown();
}

bool NvEncD3D12::LoadNvEncApi() {
    if (m_hNvEncDll) return true;

    m_hNvEncDll = LoadLibraryA("nvEncodeAPI64.dll");
    if (!m_hNvEncDll) {
        std::cerr << "[OpenLinkVR-NVENC] Error: nvEncodeAPI64.dll introuvable." << std::endl;
        return false;
    }

    auto createInstance = (PNVENCODEAPICREATEINSTANCE)GetProcAddress(m_hNvEncDll, "NvEncodeAPICreateInstance");
    if (!createInstance) {
        std::cerr << "[OpenLinkVR-NVENC] Error: NvEncodeAPICreateInstance export manquant." << std::endl;
        return false;
    }

    m_nvEnc.version = NV_ENCODE_API_FUNCTION_LIST_VER;
    NV_ENC_STATUS status = createInstance(&m_nvEnc);
    if (status != NV_ENC_SUCCESS) {
        std::cerr << "[OpenLinkVR-NVENC] Error: NvEncodeAPICreateInstance echec status=" << status << std::endl;
        return false;
    }

    return true;
}

bool NvEncD3D12::Initialize(ID3D12Device* device, ID3D12CommandQueue* commandQueue, 
                            uint32_t width, uint32_t height, uint32_t fps, 
                            uint32_t bitrateMbps, bool useHevc) {
    if (m_initialized) Shutdown();

    if (!LoadNvEncApi()) return false;

    m_device = device;
    m_queue = commandQueue;
    m_width = width;
    m_height = height;
    m_fps = fps;
    m_bitrateMbps = bitrateMbps;
    m_useHevc = useHevc;

    // 1. Ouvrir la session d'encodage D3D12
    NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS sessionParams = {};
    sessionParams.version = NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS_VER;
    sessionParams.deviceType = NV_ENC_DEVICE_TYPE_DIRECTX12;
    sessionParams.device = (void*)commandQueue; // Pour D3D12, NVENC prend la CommandQueue
    sessionParams.apiVersion = NVENCAPI_VERSION;

    NV_ENC_STATUS status = m_nvEnc.nvEncOpenEncodeSessionEx(&sessionParams, &m_encoder);
    if (status != NV_ENC_SUCCESS) {
        // Fallback si D3D12 direct demande l'ID3D12Device
        sessionParams.device = (void*)device;
        status = m_nvEnc.nvEncOpenEncodeSessionEx(&sessionParams, &m_encoder);
        if (status != NV_ENC_SUCCESS) {
            std::cerr << "[OpenLinkVR-NVENC] Erreur nvEncOpenEncodeSessionEx: " << status << std::endl;
            return false;
        }
    }

    // 2. Configurer le codec et le preset ultra-rapide P1 / Low Latency
    NV_ENC_INITIALIZE_PARAMS initParams = {};
    initParams.version = NV_ENC_INITIALIZE_PARAMS_VER;
    initParams.encodeGUID = m_useHevc ? NV_ENC_CODEC_HEVC_GUID : NV_ENC_CODEC_H264_GUID;
    initParams.presetGUID = NV_ENC_PRESET_P1_GUID; // Ultra-faible latence (idéal BeamNG)
    initParams.encodeWidth = m_width;
    initParams.encodeHeight = m_height;
    initParams.darWidth = m_width;
    initParams.darHeight = m_height;
    initParams.frameRateNum = m_fps;
    initParams.frameRateDen = 1;
    initParams.enablePTD = 1;

    NV_ENC_CONFIG encConfig = {};
    encConfig.version = NV_ENC_CONFIG_VER;
    encConfig.gopLength = m_fps * 2; // I-frame toutes les 2 secondes max
    encConfig.frameIntervalP = 1;     // Pas de B-frames pour latence minimale (0ms delay)
    encConfig.rcParams.rateControlMode = 2; // CBR faible latence
    encConfig.rcParams.averageBitRate = m_bitrateMbps * 1000 * 1000;
    encConfig.rcParams.maxBitRate = m_bitrateMbps * 1000 * 1000;

    initParams.encodeConfig = &encConfig;

    status = m_nvEnc.nvEncInitializeEncoder(m_encoder, &initParams);
    if (status != NV_ENC_SUCCESS) {
        std::cerr << "[OpenLinkVR-NVENC] Erreur nvEncInitializeEncoder: " << status << std::endl;
        return false;
    }

    // 3. Créer le buffer de sortie bitstream
    NV_ENC_CREATE_BITSTREAM_BUFFER bitstreamParams = {};
    bitstreamParams.version = NV_ENC_CREATE_BITSTREAM_BUFFER_VER;
    bitstreamParams.size = 8 * 1024 * 1024; // 8 Mo de buffer (largement suffisant pour une frame 4K)
    status = m_nvEnc.nvEncCreateBitstreamBuffer(m_encoder, &bitstreamParams);
    if (status != NV_ENC_SUCCESS) {
        std::cerr << "[OpenLinkVR-NVENC] Erreur nvEncCreateBitstreamBuffer: " << status << std::endl;
        return false;
    }
    m_bitstreamBuffer = bitstreamParams.bitstreamBuffer;

    m_initialized = true;
    std::cout << "[OpenLinkVR-NVENC] Initialise avec succes: " << m_width << "x" << m_height 
              << " @" << m_fps << " FPS, " << m_bitrateMbps << " Mbps (" 
              << (m_useHevc ? "HEVC" : "H.264") << ") en mode Zero-Copy D3D12." << std::endl;
    return true;
}

bool NvEncD3D12::RegisterResource(ID3D12Resource* d3d12Resource, uint32_t index) {
    if (!m_initialized || !d3d12Resource) return false;

    if (index >= m_registeredResources.size()) {
        m_registeredResources.resize(index + 1, nullptr);
    }

    if (m_registeredResources[index]) {
        m_nvEnc.nvEncUnregisterResource(m_encoder, m_registeredResources[index]);
        m_registeredResources[index] = nullptr;
    }

    NV_ENC_REGISTER_RESOURCE regParams = {};
    regParams.version = NV_ENC_REGISTER_RESOURCE_VER;
    regParams.resourceType = NV_ENC_INPUT_RESOURCE_TYPE_DIRECTX;
    regParams.width = m_width;
    regParams.height = m_height;
    regParams.pitch = m_width * 4;
    regParams.resourceToRegister = (void*)d3d12Resource;
    regParams.bufferFormat = NV_ENC_BUFFER_FORMAT_ARGB;

    NV_ENC_STATUS status = m_nvEnc.nvEncRegisterResource(m_encoder, &regParams);
    if (status != NV_ENC_SUCCESS) {
        std::cerr << "[OpenLinkVR-NVENC] Erreur nvEncRegisterResource index=" << index << ": " << status << std::endl;
        return false;
    }

    m_registeredResources[index] = regParams.registeredResource;
    return true;
}

bool NvEncD3D12::EncodeFrame(uint32_t resourceIndex, uint64_t frameIndex, 
                             std::vector<uint8_t>& outBitstream, bool forceKeyframe) {
    if (!m_initialized || resourceIndex >= m_registeredResources.size() || !m_registeredResources[resourceIndex]) {
        return false;
    }

    // 1. Mapper la ressource D3D12
    NV_ENC_MAP_INPUT_RESOURCE mapParams = {};
    mapParams.version = NV_ENC_MAP_INPUT_RESOURCE_VER;
    mapParams.registeredResource = m_registeredResources[resourceIndex];

    NV_ENC_STATUS status = m_nvEnc.nvEncMapInputResource(m_encoder, &mapParams);
    if (status != NV_ENC_SUCCESS) {
        std::cerr << "[OpenLinkVR-NVENC] Erreur MapInputResource: " << status << std::endl;
        return false;
    }

    // 2. Encoder la texture directement sur le GPU
    NV_ENC_PIC_PARAMS picParams = {};
    picParams.version = NV_ENC_PIC_PARAMS_VER;
    picParams.inputWidth = m_width;
    picParams.inputHeight = m_height;
    picParams.inputPitch = m_width * 4;
    picParams.inputBuffer = mapParams.mappedResource;
    picParams.outputBitstream = m_bitstreamBuffer;
    picParams.bufferFmt = NV_ENC_BUFFER_FORMAT_ARGB;
    picParams.frameIdx = (uint32_t)frameIndex;
    if (forceKeyframe) {
        picParams.encodePicFlags = 1; // Force IDR frame
    }

    status = m_nvEnc.nvEncEncodePicture(m_encoder, &picParams);
    if (status != NV_ENC_SUCCESS) {
        m_nvEnc.nvEncUnmapInputResource(m_encoder, mapParams.mappedResource);
        std::cerr << "[OpenLinkVR-NVENC] Erreur nvEncEncodePicture: " << status << std::endl;
        return false;
    }

    // 3. Récupérer le bitstream encodé
    NV_ENC_LOCK_BITSTREAM lockParams = {};
    lockParams.version = NV_ENC_LOCK_BITSTREAM_VER;
    lockParams.outputBitstream = m_bitstreamBuffer;
    lockParams.doNotWait = 0;

    status = m_nvEnc.nvEncLockBitstream(m_encoder, &lockParams);
    if (status == NV_ENC_SUCCESS) {
        outBitstream.resize(lockParams.bitstreamSizeInBytes);
        memcpy(outBitstream.data(), lockParams.bitstreamBufferPtr, lockParams.bitstreamSizeInBytes);
        m_nvEnc.nvEncUnlockBitstream(m_encoder, m_bitstreamBuffer);
    }

    m_nvEnc.nvEncUnmapInputResource(m_encoder, mapParams.mappedResource);
    return (status == NV_ENC_SUCCESS);
}

void NvEncD3D12::Shutdown() {
    if (!m_initialized) return;

    for (auto reg : m_registeredResources) {
        if (reg) m_nvEnc.nvEncUnregisterResource(m_encoder, reg);
    }
    m_registeredResources.clear();

    if (m_bitstreamBuffer) {
        m_nvEnc.nvEncDestroyBitstreamBuffer(m_encoder, m_bitstreamBuffer);
        m_bitstreamBuffer = nullptr;
    }

    if (m_encoder) {
        m_nvEnc.nvEncDestroyEncoder(m_encoder);
        m_encoder = nullptr;
    }

    if (m_hNvEncDll) {
        FreeLibrary(m_hNvEncDll);
        m_hNvEncDll = nullptr;
    }

    m_initialized = false;
    std::cout << "[OpenLinkVR-NVENC] Encodeur arrete." << std::endl;
}
