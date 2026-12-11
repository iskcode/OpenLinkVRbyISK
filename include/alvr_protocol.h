#pragma once

#include <stdint.h>

#pragma pack(push, 1)

enum AlvrPacketType : uint8_t {
    ALVR_PACKET_HANDSHAKE_CLIENT = 1,
    ALVR_PACKET_HANDSHAKE_SERVER = 2,
    ALVR_PACKET_TRACKING = 3,
    ALVR_PACKET_VIDEO_FRAME = 4,
    ALVR_PACKET_HEARTBEAT = 5,
};

struct AlvrHandshakeClient {
    uint8_t packetType; // ALVR_PACKET_HANDSHAKE_CLIENT
    char magic[4];      // "ALVR"
    uint32_t version;
    uint32_t renderWidth;
    uint32_t renderHeight;
    uint32_t refreshRate;
};

struct AlvrHandshakeServer {
    uint8_t packetType; // ALVR_PACKET_HANDSHAKE_SERVER
    char magic[4];      // "ALVR"
    uint32_t version;
    uint32_t codec;     // 0 = H.264, 1 = HEVC
    uint32_t bitrateMbps;
};

struct AlvrTrackingPose {
    float orientation[4]; // x, y, z, w
    float position[3];    // x, y, z
    float linearVelocity[3];
    float angularVelocity[3];
};

struct AlvrTrackingData {
    uint8_t packetType; // ALVR_PACKET_TRACKING
    uint64_t targetTimestampNs;
    AlvrTrackingPose headPose;
    AlvrTrackingPose leftHandPose;
    AlvrTrackingPose rightHandPose;
    uint32_t controllerButtons[2];
};

struct AlvrVideoHeader {
    uint8_t packetType; // ALVR_PACKET_VIDEO_FRAME
    uint32_t frameIndex;
    uint64_t trackingTimestampNs;
    uint32_t payloadSize;
    uint8_t isKeyFrame;
};

#pragma pack(pop)
