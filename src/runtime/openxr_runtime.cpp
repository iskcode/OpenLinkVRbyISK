#include "openxr_runtime.h"
#include "../encoder/nvenc_d3d12.h"
#include "../transport/usb_adb_manager.h"
#include "../transport/alvr_streamer.h"
#include <iostream>
#include <string>
#include <vector>
#include <chrono>

struct RuntimeContext {
    bool initialized = false;
    uint32_t width = 2048;
    uint32_t height = 2048;
    uint32_t fps = 90;
    uint32_t bitrateMbps = 250;
    bool useHevc = false;

    ID3D12Device* device = nullptr;
    ID3D12CommandQueue* queue = nullptr;

    std::unique_ptr<NvEncD3D12> encoder;
    std::unique_ptr<UsbAdbManager> adb;
    std::unique_ptr<AlvrStreamer> streamer;

    uint64_t frameIndex = 0;
    std::vector<ID3D12Resource*> swapchainTextures;
    uint32_t currentAcquiredIndex = 0;
};

static RuntimeContext g_ctx;

// Fonctions d'extension et de plateforme
static XrResult xrGetD3D12GraphicsRequirementsKHR_impl(
    XrInstance instance,
    XrSystemId systemId,
    XrGraphicsRequirementsD3D12KHR* graphicsRequirements) {
    if (!graphicsRequirements) return XR_ERROR_VALIDATION_FAILURE;

    graphicsRequirements->type = XR_TYPE_GRAPHICS_REQUIREMENTS_D3D12_KHR;
    graphicsRequirements->next = nullptr;
    graphicsRequirements->minFeatureLevel = D3D_FEATURE_LEVEL_11_0;

    // Récupérer le LUID de la carte active
    IDXGIFactory1* factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
        IDXGIAdapter1* adapter = nullptr;
        if (SUCCEEDED(factory->EnumAdapters1(0, &adapter))) {
            DXGI_ADAPTER_DESC1 desc;
            adapter->GetDesc1(&desc);
            graphicsRequirements->adapterLuid = desc.AdapterLuid;
            adapter->Release();
        }
        factory->Release();
    }
    return XR_SUCCESS;
}

static XrResult xrGetSystem_impl(XrInstance instance, const XrSystemGetInfo* getInfo, XrSystemId* systemId) {
    if (!systemId) return XR_ERROR_VALIDATION_FAILURE;
    *systemId = 1;
    return XR_SUCCESS;
}

static XrResult xrGetSystemProperties_impl(XrInstance instance, XrSystemId systemId, XrSystemProperties* properties) {
    if (!properties) return XR_ERROR_VALIDATION_FAILURE;
    properties->systemId = 1;
    properties->vendorId = 0x10DE; // NVIDIA
    strncpy_s(properties->systemName, "OpenLinkVR Direct D3D12 Runtime", sizeof(properties->systemName));
    properties->graphicsProperties.maxSwapchainImageWidth = 4096;
    properties->graphicsProperties.maxSwapchainImageHeight = 4096;
    properties->graphicsProperties.maxLayerCount = 1;
    properties->trackingProperties.orientationTracking = 1;
    properties->trackingProperties.positionTracking = 1;
    return XR_SUCCESS;
}

static XrResult xrEnumerateViewConfigurations_impl(XrInstance instance, XrSystemId systemId, uint32_t viewConfigurationTypeCapacityInput, uint32_t* viewConfigurationTypeCountOutput, XrViewConfigurationType* viewConfigurationTypes) {
    if (viewConfigurationTypeCountOutput) *viewConfigurationTypeCountOutput = 1;
    if (viewConfigurationTypeCapacityInput > 0 && viewConfigurationTypes) {
        viewConfigurationTypes[0] = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    }
    return XR_SUCCESS;
}

static XrResult xrEnumerateViewConfigurationViews_impl(XrInstance instance, XrSystemId systemId, XrViewConfigurationType viewConfigurationType, uint32_t viewCapacityInput, uint32_t* viewCountOutput, XrViewConfigurationView* views) {
    if (viewCountOutput) *viewCountOutput = 2; // Left Eye & Right Eye
    if (viewCapacityInput >= 2 && views) {
        for (int i = 0; i < 2; ++i) {
            views[i].type = XR_TYPE_VIEW_CONFIGURATION_VIEW;
            views[i].next = nullptr;
            views[i].recommendedImageRectWidth = g_ctx.width;
            views[i].maxImageRectWidth = 4096;
            views[i].recommendedImageRectHeight = g_ctx.height;
            views[i].maxImageRectHeight = 4096;
            views[i].recommendedSwapchainSampleCount = 1;
            views[i].maxSwapchainSampleCount = 1;
        }
    }
    return XR_SUCCESS;
}

static XrResult xrCreateSession_impl(XrInstance instance, const XrSessionCreateInfo* createInfo, XrSession* session) {
    if (!createInfo || !session) return XR_ERROR_VALIDATION_FAILURE;

    // Récupérer le binding D3D12 passé par BeamNG
    const XrGraphicsBindingD3D12KHR* d3d12Binding = nullptr;
    const XrStructureType* next = (const XrStructureType*)createInfo->next;
    while (next) {
        if (*next == XR_TYPE_GRAPHICS_BINDING_D3D12_KHR) {
            d3d12Binding = (const XrGraphicsBindingD3D12KHR*)next;
            break;
        }
        next = (const XrStructureType*)*((const void**)(next + 1));
    }

    if (!d3d12Binding || !d3d12Binding->device || !d3d12Binding->queue) {
        std::cerr << "[OpenLinkVR] Erreur: GraphicsBindingD3D12 manquant." << std::endl;
        return XR_ERROR_GRAPHICS_REQUIREMENTS_CALL_MISSING;
    }

    g_ctx.device = d3d12Binding->device;
    g_ctx.queue = d3d12Binding->queue;

    // 1. Initialiser le transport USB via ADB
    g_ctx.adb = std::make_unique<UsbAdbManager>();
    g_ctx.adb->SetupPortForward(9944, 9944);

    // 2. Démarrer le streamer ALVR
    g_ctx.streamer = std::make_unique<AlvrStreamer>();
    g_ctx.streamer->Start(9944, g_ctx.width * 2, g_ctx.height, g_ctx.fps, g_ctx.bitrateMbps, g_ctx.useHevc);

    // 3. Initialiser l'encodeur matériel NVENC Zero-Copy D3D12
    g_ctx.encoder = std::make_unique<NvEncD3D12>();
    bool ok = g_ctx.encoder->Initialize(g_ctx.device, g_ctx.queue, g_ctx.width * 2, g_ctx.height, 
                                        g_ctx.fps, g_ctx.bitrateMbps, g_ctx.useHevc);
    if (!ok) {
        std::cerr << "[OpenLinkVR] Warning: Initialisation NVENC reessayera sur la swapchain." << std::endl;
    }

    *session = (XrSession)0x1337;
    g_ctx.initialized = true;
    std::cout << "[OpenLinkVR] Session VR creee avec succes pour BeamNG.drive !" << std::endl;
    return XR_SUCCESS;
}

static XrResult xrDestroySession_impl(XrSession session) {
    if (g_ctx.streamer) g_ctx.streamer->Stop();
    if (g_ctx.encoder) g_ctx.encoder->Shutdown();
    g_ctx.swapchainTextures.clear();
    g_ctx.initialized = false;
    return XR_SUCCESS;
}

static XrResult xrCreateSwapchain_impl(XrSession session, const XrSwapchainCreateInfo* createInfo, XrSwapchain* swapchain) {
    if (!createInfo || !swapchain) return XR_ERROR_VALIDATION_FAILURE;

    // Créer un buffer double ou triple pour BeamNG
    uint32_t imageCount = 3;
    g_ctx.swapchainTextures.resize(imageCount);

    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Alignment = 0;
    desc.Width = createInfo->width;
    desc.Height = createInfo->height;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = (DXGI_FORMAT)createInfo->format;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    for (uint32_t i = 0; i < imageCount; ++i) {
        ID3D12Resource* res = nullptr;
        HRESULT hr = g_ctx.device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &desc,
            D3D12_RESOURCE_STATE_COMMON,
            nullptr,
            IID_PPV_ARGS(&res)
        );

        if (SUCCEEDED(hr)) {
            g_ctx.swapchainTextures[i] = res;
            if (g_ctx.encoder && g_ctx.encoder->IsInitialized()) {
                g_ctx.encoder->RegisterResource(res, i);
            }
        }
    }

    *swapchain = (XrSwapchain)0x2001;
    return XR_SUCCESS;
}

static XrResult xrEnumerateSwapchainImages_impl(XrSwapchain swapchain, uint32_t imageCapacityInput, uint32_t* imageCountOutput, XrSwapchainImageBaseHeader* images) {
    if (imageCountOutput) *imageCountOutput = (uint32_t)g_ctx.swapchainTextures.size();
    if (imageCapacityInput >= g_ctx.swapchainTextures.size() && images) {
        XrSwapchainImageD3D12KHR* d3dImages = (XrSwapchainImageD3D12KHR*)images;
        for (size_t i = 0; i < g_ctx.swapchainTextures.size(); ++i) {
            d3dImages[i].type = XR_TYPE_SWAPCHAIN_IMAGE_D3D12_KHR;
            d3dImages[i].next = nullptr;
            d3dImages[i].texture = g_ctx.swapchainTextures[i];
        }
    }
    return XR_SUCCESS;
}

static XrResult xrAcquireSwapchainImage_impl(XrSwapchain swapchain, const XrSwapchainImageAcquireInfo* acquireInfo, uint32_t* index) {
    if (!index) return XR_ERROR_VALIDATION_FAILURE;
    *index = g_ctx.currentAcquiredIndex;
    return XR_SUCCESS;
}

static XrResult xrWaitSwapchainImage_impl(XrSwapchain swapchain, const XrSwapchainImageWaitInfo* waitInfo) {
    return XR_SUCCESS;
}

static XrResult xrReleaseSwapchainImage_impl(XrSwapchain swapchain, const XrSwapchainImageReleaseInfo* releaseInfo) {
    g_ctx.currentAcquiredIndex = (g_ctx.currentAcquiredIndex + 1) % g_ctx.swapchainTextures.size();
    return XR_SUCCESS;
}

static XrResult xrWaitFrame_impl(XrSession session, const XrFrameWaitInfo* frameWaitInfo, XrFrameState* frameState) {
    if (!frameState) return XR_ERROR_VALIDATION_FAILURE;

    static auto lastTime = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    int frameTargetMs = 1000 / g_ctx.fps;
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTime).count();
    if (elapsedMs < frameTargetMs) {
        std::this_thread::sleep_for(std::chrono::milliseconds(frameTargetMs - elapsedMs));
    }
    lastTime = std::chrono::steady_clock::now();

    frameState->type = XR_TYPE_FRAME_STATE;
    frameState->next = nullptr;
    frameState->predictedDisplayTime = std::chrono::duration_cast<std::chrono::nanoseconds>(lastTime.time_since_epoch()).count();
    frameState->predictedDisplayPeriod = 1000000000 / g_ctx.fps;
    frameState->shouldRender = 1;
    return XR_SUCCESS;
}

static XrResult xrBeginFrame_impl(XrSession session, const XrFrameBeginInfo* frameBeginInfo) {
    return XR_SUCCESS;
}

static XrResult xrEndFrame_impl(XrSession session, const XrFrameEndInfo* frameEndInfo) {
    g_ctx.frameIndex++;

    // Encodage direct NVENC Zero-Copy de la dernière swapchain rendue
    if (g_ctx.encoder && g_ctx.encoder->IsInitialized() && g_ctx.streamer) {
        std::vector<uint8_t> bitstream;
        uint32_t texIdx = (g_ctx.currentAcquiredIndex == 0) ? (uint32_t)g_ctx.swapchainTextures.size() - 1 : g_ctx.currentAcquiredIndex - 1;
        bool isKeyFrame = (g_ctx.frameIndex % (g_ctx.fps * 2) == 1);

        if (g_ctx.encoder->EncodeFrame(texIdx, g_ctx.frameIndex, bitstream, isKeyFrame)) {
            // Streaming USB direct vers le Quest
            g_ctx.streamer->SendVideoFrame((uint32_t)g_ctx.frameIndex, frameEndInfo->displayTime, 
                                           bitstream.data(), bitstream.size(), isKeyFrame);
        }
    }
    return XR_SUCCESS;
}

static XrResult xrLocateViews_impl(XrSession session, const void* viewLocateInfo, void* viewState, uint32_t viewCapacityInput, uint32_t* viewCountOutput, XrView* views) {
    if (viewCountOutput) *viewCountOutput = 2;
    if (viewCapacityInput >= 2 && views) {
        AlvrTrackingData tracking = {};
        if (g_ctx.streamer) {
            g_ctx.streamer->GetLatestTracking(tracking);
        }

        for (int i = 0; i < 2; ++i) {
            views[i].type = XR_TYPE_VIEW;
            views[i].next = nullptr;
            // Orientation et position de la tête reçues en temps réel du Quest
            views[i].pose.orientation.x = tracking.headPose.orientation[0];
            views[i].pose.orientation.y = tracking.headPose.orientation[1];
            views[i].pose.orientation.z = tracking.headPose.orientation[2];
            views[i].pose.orientation.w = tracking.headPose.orientation[3];

            // Écart interpupillaire (IPD) standard ~64mm
            float ipdOffset = (i == 0) ? -0.032f : 0.032f;
            views[i].pose.position.x = tracking.headPose.position[0] + ipdOffset;
            views[i].pose.position.y = tracking.headPose.position[1];
            views[i].pose.position.z = tracking.headPose.position[2];

            // FOV du Meta Quest
            views[i].fov.angleLeft = -0.85f;
            views[i].fov.angleRight = 0.85f;
            views[i].fov.angleUp = 0.85f;
            views[i].fov.angleDown = -0.85f;
        }
    }
    return XR_SUCCESS;
}

// Table de distribution OpenXR
OPENLINKVR_API XrResult xrGetInstanceProcAddr(
    XrInstance instance,
    const char* name,
    PFN_xrVoidFunction* function) {
    if (!name || !function) return XR_ERROR_VALIDATION_FAILURE;

    std::string sName = name;
    if (sName == "xrCreateInstance") *function = (PFN_xrVoidFunction)xrCreateInstance;
    else if (sName == "xrDestroyInstance") *function = (PFN_xrVoidFunction)xrDestroyInstance;
    else if (sName == "xrGetInstanceProperties") *function = (PFN_xrVoidFunction)xrGetInstanceProperties;
    else if (sName == "xrGetSystem") *function = (PFN_xrVoidFunction)xrGetSystem_impl;
    else if (sName == "xrGetSystemProperties") *function = (PFN_xrVoidFunction)xrGetSystemProperties_impl;
    else if (sName == "xrEnumerateViewConfigurations") *function = (PFN_xrVoidFunction)xrEnumerateViewConfigurations_impl;
    else if (sName == "xrEnumerateViewConfigurationViews") *function = (PFN_xrVoidFunction)xrEnumerateViewConfigurationViews_impl;
    else if (sName == "xrGetD3D12GraphicsRequirementsKHR") *function = (PFN_xrVoidFunction)xrGetD3D12GraphicsRequirementsKHR_impl;
    else if (sName == "xrCreateSession") *function = (PFN_xrVoidFunction)xrCreateSession_impl;
    else if (sName == "xrDestroySession") *function = (PFN_xrVoidFunction)xrDestroySession_impl;
    else if (sName == "xrCreateSwapchain") *function = (PFN_xrVoidFunction)xrCreateSwapchain_impl;
    else if (sName == "xrEnumerateSwapchainImages") *function = (PFN_xrVoidFunction)xrEnumerateSwapchainImages_impl;
    else if (sName == "xrAcquireSwapchainImage") *function = (PFN_xrVoidFunction)xrAcquireSwapchainImage_impl;
    else if (sName == "xrWaitSwapchainImage") *function = (PFN_xrVoidFunction)xrWaitSwapchainImage_impl;
    else if (sName == "xrReleaseSwapchainImage") *function = (PFN_xrVoidFunction)xrReleaseSwapchainImage_impl;
    else if (sName == "xrWaitFrame") *function = (PFN_xrVoidFunction)xrWaitFrame_impl;
    else if (sName == "xrBeginFrame") *function = (PFN_xrVoidFunction)xrBeginFrame_impl;
    else if (sName == "xrEndFrame") *function = (PFN_xrVoidFunction)xrEndFrame_impl;
    else if (sName == "xrLocateViews") *function = (PFN_xrVoidFunction)xrLocateViews_impl;
    else {
        *function = nullptr;
        return XR_ERROR_FUNCTION_UNSUPPORTED;
    }

    return XR_SUCCESS;
}

OPENLINKVR_API XrResult xrCreateInstance(const XrInstanceCreateInfo* createInfo, XrInstance* instance) {
    if (!instance) return XR_ERROR_VALIDATION_FAILURE;
    *instance = (XrInstance)0x4242;
    std::cout << "[OpenLinkVR] Instance OpenXR initialisee !" << std::endl;
    return XR_SUCCESS;
}

OPENLINKVR_API XrResult xrDestroyInstance(XrInstance instance) {
    return XR_SUCCESS;
}

OPENLINKVR_API XrResult xrGetInstanceProperties(XrInstance instance, XrInstanceProperties* instanceProperties) {
    if (!instanceProperties) return XR_ERROR_VALIDATION_FAILURE;
    instanceProperties->type = XR_TYPE_INSTANCE_PROPERTIES;
    instanceProperties->next = nullptr;
    strncpy_s(instanceProperties->runtimeName, "OpenLinkVR Ultra-Low-Latency D3D12", sizeof(instanceProperties->runtimeName));
    instanceProperties->runtimeVersion = 1;
    return XR_SUCCESS;
}
