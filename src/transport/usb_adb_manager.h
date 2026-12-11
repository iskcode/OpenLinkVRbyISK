#pragma once

#include <string>
#include <vector>

struct AdbDevice {
    std::string serial;
    std::string model;
    bool isAuthorized = false;
};

class UsbAdbManager {
public:
    UsbAdbManager();
    ~UsbAdbManager();

    bool LocateAdb();
    bool SetupPortForward(uint16_t localPort, uint16_t remotePort);
    bool RemovePortForward(uint16_t localPort);
    std::vector<AdbDevice> GetConnectedDevices();
    bool IsQuestConnected();

    std::string GetAdbPath() const { return m_adbPath; }

private:
    std::string RunCommand(const std::string& cmd);
    std::string m_adbPath;
};
