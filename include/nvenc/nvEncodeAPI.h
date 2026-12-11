#pragma once

#include <windows.h>
#include <stdint.h>

#define NVENCAPI_MAJOR_VERSION 12
#define NVENCAPI_MINOR_VERSION 0
#define NVENCAPI_VERSION (NVENCAPI_MAJOR_VERSION | (NVENCAPI_MINOR_VERSION << 24))

typedef void* NV_ENC_INPUT_PTR;
typedef void* NV_ENC_OUTPUT_PTR;
typedef void* NV_ENC_REGISTERED_PTR;

typedef enum _NV_ENC_STATUS {
    NV_ENC_SUCCESS = 0,
    NV_ENC_ERR_NO_ENCODE_DEVICE = 1,
    NV_ENC_ERR_UNSUPPORTED_DEVICE = 2,
    NV_ENC_ERR_INVALID_ENCODERDEVICE = 3,
    NV_ENC_ERR_INVALID_DEVICE = 4,
    NV_ENC_ERR_DEVICE_NOT_EXIST = 5,
    NV_ENC_ERR_INVALID_PTR = 6,
    NV_ENC_ERR_INVALID_EVENT = 7,
    NV_ENC_ERR_INVALID_PARAM = 8,
    NV_ENC_ERR_INVALID_CALL = 9,
    NV_ENC_ERR_OUT_OF_MEMORY = 10,
    NV_ENC_ERR_ENCODER_NOT_INITIALIZED = 11,
    NV_ENC_ERR_UNSUPPORTED_PARAM = 12,
    NV_ENC_ERR_LOCK_BUSY = 13,
    NV_ENC_ERR_NOT_ENOUGH_BUFFER = 14,
    NV_ENC_ERR_INVALID_VERSION = 15,
    NV_ENC_ERR_MAP_FAILED = 16,
    NV_ENC_ERR_NEED_MORE_INPUT = 17,
    NV_ENC_ERR_ENCODER_BUSY = 18,
    NV_ENC_ERR_EVENT_NOT_REGISTERD = 19,
    NV_ENC_ERR_GENERIC = 20,
    NV_ENC_ERR_INCOMPATIBLE_CLIENT_KEY = 21,
    NV_ENC_ERR_UNIMPLEMENTED = 22,
    NV_ENC_ERR_RESOURCE_REGISTER_FAILED = 23,
    NV_ENC_ERR_RESOURCE_NOT_REGISTERED = 24,
    NV_ENC_ERR_RESOURCE_NOT_MAPPED = 25
} NV_ENC_STATUS;

typedef enum _NV_ENC_DEVICE_TYPE {
    NV_ENC_DEVICE_TYPE_DIRECTX = 0x0,
    NV_ENC_DEVICE_TYPE_CUDA = 0x1,
    NV_ENC_DEVICE_TYPE_CCC = 0x2,
    NV_ENC_DEVICE_TYPE_DIRECTX12 = 0x3
} NV_ENC_DEVICE_TYPE;

typedef enum _NV_ENC_INPUT_RESOURCE_TYPE {
    NV_ENC_INPUT_RESOURCE_TYPE_DIRECTX = 0x0,
    NV_ENC_INPUT_RESOURCE_TYPE_CUDADEVICEPTR = 0x1,
    NV_ENC_INPUT_RESOURCE_TYPE_CUDAARRAY = 0x2,
    NV_ENC_INPUT_RESOURCE_TYPE_OPENGL_TEX = 0x3
} NV_ENC_INPUT_RESOURCE_TYPE;

typedef enum _NV_ENC_BUFFER_FORMAT {
    NV_ENC_BUFFER_FORMAT_UNDEFINED = 0x00000000,
    NV_ENC_BUFFER_FORMAT_NV12 = 0x00000001,
    NV_ENC_BUFFER_FORMAT_YV12 = 0x00000010,
    NV_ENC_BUFFER_FORMAT_IYUV = 0x00000100,
    NV_ENC_BUFFER_FORMAT_YUV444 = 0x00001000,
    NV_ENC_BUFFER_FORMAT_YUV420_10BIT = 0x00010000,
    NV_ENC_BUFFER_FORMAT_ARGB = 0x01000000,
    NV_ENC_BUFFER_FORMAT_ARGB10 = 0x02000000,
    NV_ENC_BUFFER_FORMAT_ABGR = 0x10000000,
    NV_ENC_BUFFER_FORMAT_ABGR10 = 0x20000000
} NV_ENC_BUFFER_FORMAT;

// GUIDs
static const GUID NV_ENC_CODEC_H264_GUID = 
{ 0x6bc82762, 0x4e63, 0x4ca4, { 0xaa, 0x85, 0x1e, 0x50, 0xf3, 0x21, 0xf6, 0xbf } };

static const GUID NV_ENC_CODEC_HEVC_GUID = 
{ 0x790cdc98, 0xaf9a, 0x4176, { 0xaa, 0xcd, 0x5d, 0xee, 0x84, 0x6c, 0x11, 0xce } };

// Presets (P1 = Fastest, P7 = Slowest/Highest Quality)
static const GUID NV_ENC_PRESET_P1_GUID = 
{ 0xfc0a36d2, 0xdf03, 0x4cfc, { 0xab, 0xd0, 0x4a, 0x7a, 0x54, 0x0a, 0xa3, 0xa5 } };

static const GUID NV_ENC_PRESET_P2_GUID = 
{ 0xf89c565d, 0xa4b4, 0x4997, { 0x82, 0x42, 0x7c, 0x81, 0x93, 0x6e, 0xcd, 0x0c } };

static const GUID NV_ENC_PRESET_P3_GUID = 
{ 0x7e221cf6, 0x98f8, 0x4d59, { 0x8e, 0x65, 0xa1, 0x62, 0x7e, 0xa2, 0x48, 0x4b } };

static const GUID NV_ENC_PRESET_LOW_LATENCY_DEFAULT_GUID = 
{ 0xc5f73c68, 0x06bb, 0x4ac0, { 0x96, 0x5d, 0x46, 0x40, 0x77, 0x8d, 0x4c, 0x97 } };

typedef struct _NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS {
    uint32_t version;
    NV_ENC_DEVICE_TYPE deviceType;
    void* device;
    void* reserved;
    uint32_t apiVersion;
    void* reserved1[253];
    void* reserved2[64];
} NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS;

#define NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS_VER (sizeof(NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS) | (1 << 31))

typedef struct _NV_ENC_RC_PARAMS {
    uint32_t version;
    uint32_t rateControlMode;
    uint32_t averageBitRate;
    uint32_t maxBitRate;
    uint32_t enableMinQP : 1;
    uint32_t enableMaxQP : 1;
    uint32_t enableInitialRCQP : 1;
    uint32_t enableAQ : 1;
    uint32_t reservedBitFields : 28;
    uint32_t reserved[15];
} NV_ENC_RC_PARAMS;

typedef struct _NV_ENC_CONFIG {
    uint32_t version;
    GUID profileGUID;
    uint32_t gopLength;
    int32_t frameIntervalP;
    uint32_t monoChromeEncoding;
    uint32_t frameFieldMode;
    uint32_t mvPrecision;
    NV_ENC_RC_PARAMS rcParams;
    uint8_t reserved[1024];
} NV_ENC_CONFIG;

#define NV_ENC_CONFIG_VER (sizeof(NV_ENC_CONFIG) | (8 << 24) | (1 << 31))

typedef struct _NV_ENC_INITIALIZE_PARAMS {
    uint32_t version;
    GUID encodeGUID;
    GUID presetGUID;
    uint32_t encodeWidth;
    uint32_t encodeHeight;
    uint32_t darWidth;
    uint32_t darHeight;
    uint32_t frameRateNum;
    uint32_t frameRateDen;
    uint32_t enableEncodeAsync;
    uint32_t enablePTD;
    uint32_t reportSliceOffsets : 1;
    uint32_t enableSubFrameWrite : 1;
    uint32_t enableExternalMEHints : 1;
    uint32_t enableMEOnlyMode : 1;
    uint32_t enableWeightedPrediction : 1;
    uint32_t reservedBitFields : 27;
    uint32_t privDataSize;
    void* privData;
    NV_ENC_CONFIG* encodeConfig;
    uint32_t maxEncodeWidth;
    uint32_t maxEncodeHeight;
    uint8_t reserved[256];
} NV_ENC_INITIALIZE_PARAMS;

#define NV_ENC_INITIALIZE_PARAMS_VER (sizeof(NV_ENC_INITIALIZE_PARAMS) | (5 << 24) | (1 << 31))

typedef struct _NV_ENC_CREATE_BITSTREAM_BUFFER {
    uint32_t version;
    uint32_t size;
    uint32_t memoryHeap;
    uint32_t reserved;
    NV_ENC_OUTPUT_PTR bitstreamBuffer;
    void* bitstreamBufferPtr;
    uint32_t reserved1[58];
    void* reserved2[64];
} NV_ENC_CREATE_BITSTREAM_BUFFER;

#define NV_ENC_CREATE_BITSTREAM_BUFFER_VER (sizeof(NV_ENC_CREATE_BITSTREAM_BUFFER) | (1 << 31))

typedef struct _NV_ENC_REGISTER_RESOURCE {
    uint32_t version;
    NV_ENC_INPUT_RESOURCE_TYPE resourceType;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    void* resourceToRegister;
    NV_ENC_REGISTERED_PTR registeredResource;
    NV_ENC_BUFFER_FORMAT bufferFormat;
    uint32_t bufferUsage;
    void* reserved1[247];
    void* reserved2[60];
} NV_ENC_REGISTER_RESOURCE;

#define NV_ENC_REGISTER_RESOURCE_VER (sizeof(NV_ENC_REGISTER_RESOURCE) | (4 << 24) | (1 << 31))

typedef struct _NV_ENC_MAP_INPUT_RESOURCE {
    uint32_t version;
    uint32_t subResourceIndex;
    void* inputResource;
    NV_ENC_REGISTERED_PTR registeredResource;
    NV_ENC_INPUT_PTR mappedResource;
    NV_ENC_BUFFER_FORMAT mappedBufferFmt;
    uint32_t reserved1[251];
    void* reserved2[63];
} NV_ENC_MAP_INPUT_RESOURCE;

#define NV_ENC_MAP_INPUT_RESOURCE_VER (sizeof(NV_ENC_MAP_INPUT_RESOURCE) | (4 << 24) | (1 << 31))

typedef struct _NV_ENC_PIC_PARAMS {
    uint32_t version;
    uint32_t inputWidth;
    uint32_t inputHeight;
    uint32_t inputPitch;
    uint32_t encodePicFlags;
    uint32_t frameIdx;
    uint64_t inputTimeStamp;
    uint64_t inputDuration;
    NV_ENC_INPUT_PTR inputBuffer;
    NV_ENC_OUTPUT_PTR outputBitstream;
    void* completionEvent;
    NV_ENC_BUFFER_FORMAT bufferFmt;
    uint32_t pictureStruct;
    uint32_t pictureType;
    uint8_t reserved[512];
} NV_ENC_PIC_PARAMS;

#define NV_ENC_PIC_PARAMS_VER (sizeof(NV_ENC_PIC_PARAMS) | (6 << 24) | (1 << 31))

typedef struct _NV_ENC_LOCK_BITSTREAM {
    uint32_t version;
    uint32_t doNotWait : 1;
    uint32_t ltrFrame : 1;
    uint32_t reservedBitFields : 30;
    NV_ENC_OUTPUT_PTR outputBitstream;
    void* bitstreamBufferPtr;
    uint32_t bitstreamSizeInBytes;
    uint32_t picType;
    uint32_t frameIdx;
    uint64_t frameAvgQP;
    uint32_t frameSatd;
    uint32_t ltrFrameIdx;
    uint32_t ltrFrameBitmap;
    uint8_t reserved[256];
} NV_ENC_LOCK_BITSTREAM;

#define NV_ENC_LOCK_BITSTREAM_VER (sizeof(NV_ENC_LOCK_BITSTREAM) | (2 << 24) | (1 << 31))

typedef struct _NV_ENCODE_API_FUNCTION_LIST NV_ENCODE_API_FUNCTION_LIST;

typedef NV_ENC_STATUS (*PNVENCOPENENCODESESSIONEX)(NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS*, void**);
typedef NV_ENC_STATUS (*PNVENCINITIALIZEENCODER)(void*, NV_ENC_INITIALIZE_PARAMS*);
typedef NV_ENC_STATUS (*PNVENCCREATEBITSTREAMBUFFER)(void*, NV_ENC_CREATE_BITSTREAM_BUFFER*);
typedef NV_ENC_STATUS (*PNVENCDESTROYBITSTREAMBUFFER)(void*, NV_ENC_OUTPUT_PTR);
typedef NV_ENC_STATUS (*PNVENCREGISTERRESOURCE)(void*, NV_ENC_REGISTER_RESOURCE*);
typedef NV_ENC_STATUS (*PNVENCUNREGISTERRESOURCE)(void*, NV_ENC_REGISTERED_PTR);
typedef NV_ENC_STATUS (*PNVENCMAPINPUTRESOURCE)(void*, NV_ENC_MAP_INPUT_RESOURCE*);
typedef NV_ENC_STATUS (*PNVENCUNMAPINPUTRESOURCE)(void*, NV_ENC_INPUT_PTR);
typedef NV_ENC_STATUS (*PNVENCENCODEPICTURE)(void*, NV_ENC_PIC_PARAMS*);
typedef NV_ENC_STATUS (*PNVENCLOCKBITSTREAM)(void*, NV_ENC_LOCK_BITSTREAM*);
typedef NV_ENC_STATUS (*PNVENCUNLOCKBITSTREAM)(void*, NV_ENC_OUTPUT_PTR);
typedef NV_ENC_STATUS (*PNVENCDESTROYENCODER)(void*);

struct _NV_ENCODE_API_FUNCTION_LIST {
    uint32_t version;
    uint32_t reserved;
    PNVENCOPENENCODESESSIONEX nvEncOpenEncodeSessionEx;
    void* nvEncGetEncodeGUIDCount;
    void* nvEncGetEncodeProfileGUIDCount;
    void* nvEncGetEncodeProfileGUIDs;
    void* nvEncGetEncodeGUIDs;
    void* nvEncGetInputFormatCount;
    void* nvEncGetInputFormats;
    void* nvEncGetEncodeCaps;
    void* nvEncGetEncodePresetCount;
    void* nvEncGetEncodePresetGUIDs;
    void* nvEncGetEncodePresetConfig;
    PNVENCINITIALIZEENCODER nvEncInitializeEncoder;
    PNVENCCREATEBITSTREAMBUFFER nvEncCreateBitstreamBuffer;
    PNVENCDESTROYBITSTREAMBUFFER nvEncDestroyBitstreamBuffer;
    void* nvEncCreateInputBuffer;
    void* nvEncDestroyInputBuffer;
    PNVENCENCODEPICTURE nvEncEncodePicture;
    void* nvEncBeginResourceAdaptation;
    void* nvEncEndResourceAdaptation;
    PNVENCLOCKBITSTREAM nvEncLockBitstream;
    PNVENCUNLOCKBITSTREAM nvEncUnlockBitstream;
    void* nvEncLockInputBuffer;
    void* nvEncUnlockInputBuffer;
    void* nvEncGetEncodeStats;
    void* nvEncGetSequenceParams;
    PNVENCREGISTERRESOURCE nvEncRegisterResource;
    PNVENCUNREGISTERRESOURCE nvEncUnregisterResource;
    PNVENCMAPINPUTRESOURCE nvEncMapInputResource;
    PNVENCUNMAPINPUTRESOURCE nvEncUnmapInputResource;
    PNVENCDESTROYENCODER nvEncDestroyEncoder;
    void* reserved2[280];
};

#define NV_ENCODE_API_FUNCTION_LIST_VER (sizeof(NV_ENCODE_API_FUNCTION_LIST) | (2 << 24) | (1 << 31))

typedef NV_ENC_STATUS (*PNVENCODEAPICREATEINSTANCE)(NV_ENCODE_API_FUNCTION_LIST*);
