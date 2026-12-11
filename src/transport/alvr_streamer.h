#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include "../../include/alvr_protocol.h"

class AlvrStreamer {
public:
    AlvrStreamer();
    ~AlvrStreamer();

    bool Start(uint16_t port, uint32_t width, uint32_t height, uint32_t fps, uint32_t bitrateMbps, bool useHevc);
    void Stop();

    bool SendVideoFrame(uint32_t frameIndex, uint64_t timestampNs, const uint8_t* data, size_t size, bool isKeyFrame);
    bool GetLatestTracking(AlvrTrackingData& outTracking);

    bool IsClientConnected() const { return m_clientConnected; }

private:
    void ServerThread();
    void ReceiveThread();

    uint16_t m_port = 9944;
    uint32_t m_width = 2048;
    uint32_t m_height = 2048;
    uint32_t m_fps = 90;
    uint32_t m_bitrateMbps = 200;
    bool m_useHevc = false;

    std::atomic<bool> m_running = false;
    std::atomic<bool> m_clientConnected = false;

    SOCKET m_listenSocket = INVALID_SOCKET;
    SOCKET m_clientSocket = INVALID_SOCKET;

    std::thread m_serverThread;
    std::thread m_receiveThread;

    std::mutex m_trackingMutex;
    AlvrTrackingData m_latestTracking = {};
};
