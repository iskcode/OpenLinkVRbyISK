#include "alvr_streamer.h"
#include <iostream>

#pragma comment(lib, "ws2_32.lib")

AlvrStreamer::AlvrStreamer() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    
    // Initialiser une pose neutre par défaut
    m_latestTracking.headPose.orientation[3] = 1.0f; // w = 1.0
}

AlvrStreamer::~AlvrStreamer() {
    Stop();
    WSACleanup();
}

bool AlvrStreamer::Start(uint16_t port, uint32_t width, uint32_t height, uint32_t fps, uint32_t bitrateMbps, bool useHevc) {
    if (m_running) Stop();

    m_port = port;
    m_width = width;
    m_height = height;
    m_fps = fps;
    m_bitrateMbps = bitrateMbps;
    m_useHevc = useHevc;

    m_listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_listenSocket == INVALID_SOCKET) return false;

    // Réutilisation d'adresse
    int opt = 1;
    setsockopt(m_listenSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(m_port);

    if (bind(m_listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(m_listenSocket);
        m_listenSocket = INVALID_SOCKET;
        return false;
    }

    if (listen(m_listenSocket, 1) == SOCKET_ERROR) {
        closesocket(m_listenSocket);
        m_listenSocket = INVALID_SOCKET;
        return false;
    }

    m_running = true;
    m_serverThread = std::thread(&AlvrStreamer::ServerThread, this);

    std::cout << "[OpenLinkVR-Streamer] Serveur en ecoute sur port " << m_port << " (USB/TCP)..." << std::endl;
    return true;
}

void AlvrStreamer::Stop() {
    m_running = false;
    m_clientConnected = false;

    if (m_listenSocket != INVALID_SOCKET) {
        closesocket(m_listenSocket);
        m_listenSocket = INVALID_SOCKET;
    }
    if (m_clientSocket != INVALID_SOCKET) {
        closesocket(m_clientSocket);
        m_clientSocket = INVALID_SOCKET;
    }

    if (m_serverThread.joinable()) m_serverThread.join();
    if (m_receiveThread.joinable()) m_receiveThread.join();
}

void AlvrStreamer::ServerThread() {
    while (m_running) {
        sockaddr_in clientAddr;
        int clientLen = sizeof(clientAddr);
        SOCKET s = accept(m_listenSocket, (sockaddr*)&clientAddr, &clientLen);
        if (s == INVALID_SOCKET) {
            if (!m_running) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        // Optimisations ultra-basse latence sur le socket USB
        int flag = 1;
        setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(flag));
        
        int bufSize = 8 * 1024 * 1024; // 8 Mo
        setsockopt(s, SOL_SOCKET, SO_SNDBUF, (char*)&bufSize, sizeof(bufSize));
        setsockopt(s, SOL_SOCKET, SO_RCVBUF, (char*)&bufSize, sizeof(bufSize));

        m_clientSocket = s;
        m_clientConnected = true;
        std::cout << "[OpenLinkVR-Streamer] Client Quest connecte via USB !" << std::endl;

        // Envoyer le Handshake serveur
        AlvrHandshakeServer handshake = {};
        handshake.packetType = ALVR_PACKET_HANDSHAKE_SERVER;
        memcpy(handshake.magic, "ALVR", 4);
        handshake.version = 1;
        handshake.codec = m_useHevc ? 1 : 0;
        handshake.bitrateMbps = m_bitrateMbps;

        send(m_clientSocket, (char*)&handshake, sizeof(handshake), 0);

        if (m_receiveThread.joinable()) m_receiveThread.join();
        m_receiveThread = std::thread(&AlvrStreamer::ReceiveThread, this);
    }
}

void AlvrStreamer::ReceiveThread() {
    while (m_running && m_clientConnected) {
        uint8_t packetType = 0;
        int res = recv(m_clientSocket, (char*)&packetType, 1, MSG_PEEK);
        if (res <= 0) {
            m_clientConnected = false;
            break;
        }

        if (packetType == ALVR_PACKET_TRACKING) {
            AlvrTrackingData tracking;
            int bytesRecv = recv(m_clientSocket, (char*)&tracking, sizeof(tracking), MSG_WAITALL);
            if (bytesRecv == sizeof(tracking)) {
                std::lock_guard<std::mutex> lock(m_trackingMutex);
                m_latestTracking = tracking;
            }
        } else if (packetType == ALVR_PACKET_HEARTBEAT) {
            uint8_t dummy;
            recv(m_clientSocket, (char*)&dummy, 1, 0);
        } else {
            // Paquet non reconnu ou padding
            uint8_t dummy;
            recv(m_clientSocket, (char*)&dummy, 1, 0);
        }
    }
    std::cout << "[OpenLinkVR-Streamer] Deconnexion propre du client Quest." << std::endl;
}

bool AlvrStreamer::SendVideoFrame(uint32_t frameIndex, uint64_t timestampNs, const uint8_t* data, size_t size, bool isKeyFrame) {
    if (!m_clientConnected || m_clientSocket == INVALID_SOCKET) return false;

    AlvrVideoHeader header = {};
    header.packetType = ALVR_PACKET_VIDEO_FRAME;
    header.frameIndex = frameIndex;
    header.trackingTimestampNs = timestampNs;
    header.payloadSize = (uint32_t)size;
    header.isKeyFrame = isKeyFrame ? 1 : 0;

    // Envoi de l'en-tête
    int sent = send(m_clientSocket, (char*)&header, sizeof(header), 0);
    if (sent <= 0) return false;

    // Envoi des NALUs vidéo brutes
    size_t totalSent = 0;
    while (totalSent < size) {
        int chunkSize = (int)min(size - totalSent, (size_t)65536);
        int n = send(m_clientSocket, (char*)data + totalSent, chunkSize, 0);
        if (n <= 0) return false;
        totalSent += n;
    }

    return true;
}

bool AlvrStreamer::GetLatestTracking(AlvrTrackingData& outTracking) {
    std::lock_guard<std::mutex> lock(m_trackingMutex);
    outTracking = m_latestTracking;
    return true;
}
