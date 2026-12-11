#include "usb_adb_manager.h"
#include <windows.h>
#include <iostream>
#include <sstream>

UsbAdbManager::UsbAdbManager() {
    LocateAdb();
}

UsbAdbManager::~UsbAdbManager() {
}

bool UsbAdbManager::LocateAdb() {
    // 1. Essayer dans SideQuest
    const char* sideQuestAdb = "C:\\Program Files\\SideQuest\\resources\\platform-tools\\adb.exe";
    if (GetFileAttributesA(sideQuestAdb) != INVALID_FILE_ATTRIBUTES) {
        m_adbPath = sideQuestAdb;
        return true;
    }

    // 2. Essayer dans le PATH système
    std::string test = RunCommand("adb version");
    if (test.find("Android Debug Bridge") != std::string::npos) {
        m_adbPath = "adb";
        return true;
    }

    // 3. Essayer dans le dossier local du projet
    const char* localAdb = "bin\\adb.exe";
    if (GetFileAttributesA(localAdb) != INVALID_FILE_ATTRIBUTES) {
        m_adbPath = localAdb;
        return true;
    }

    return false;
}

std::string UsbAdbManager::RunCommand(const std::string& cmd) {
    std::string result;
    HANDLE hPipeRead, hPipeWrite;
    SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };

    if (!CreatePipe(&hPipeRead, &hPipeWrite, &sa, 0)) return result;
    SetHandleInformation(hPipeRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si = { sizeof(STARTUPINFOA) };
    si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = hPipeWrite;
    si.hStdError = hPipeWrite;

    PROCESS_INFORMATION pi = {};
    char cmdBuffer[1024];
    strncpy_s(cmdBuffer, cmd.c_str(), sizeof(cmdBuffer) - 1);

    if (CreateProcessA(NULL, cmdBuffer, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(hPipeWrite);

        char buffer[512];
        DWORD bytesRead;
        while (ReadFile(hPipeRead, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
            buffer[bytesRead] = '\0';
            result += buffer;
        }

        WaitForSingleObject(pi.hProcess, 3000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    } else {
        CloseHandle(hPipeWrite);
    }

    CloseHandle(hPipeRead);
    return result;
}

bool UsbAdbManager::SetupPortForward(uint16_t localPort, uint16_t remotePort) {
    if (m_adbPath.empty() && !LocateAdb()) {
        std::cerr << "[OpenLinkVR-ADB] Erreur: adb.exe introuvable." << std::endl;
        return false;
    }

    std::string cmd = "\"" + m_adbPath + "\" forward tcp:" + std::to_string(localPort) + " tcp:" + std::to_string(remotePort);
    std::string res = RunCommand(cmd);
    
    // Configurer également le reverse pour le tracking UDP/TCP ultra-faible latence
    std::string cmdRev = "\"" + m_adbPath + "\" reverse tcp:" + std::to_string(remotePort) + " tcp:" + std::to_string(localPort);
    RunCommand(cmdRev);

    std::cout << "[OpenLinkVR-ADB] Port forwarding USB 3 configure: " << localPort << " <-> " << remotePort << std::endl;
    return true;
}

bool UsbAdbManager::RemovePortForward(uint16_t localPort) {
    if (m_adbPath.empty()) return false;
    std::string cmd = "\"" + m_adbPath + "\" forward --remove tcp:" + std::to_string(localPort);
    RunCommand(cmd);
    return true;
}

std::vector<AdbDevice> UsbAdbManager::GetConnectedDevices() {
    std::vector<AdbDevice> devices;
    if (m_adbPath.empty() && !LocateAdb()) return devices;

    std::string output = RunCommand("\"" + m_adbPath + "\" devices -l");
    std::istringstream stream(output);
    std::string line;

    while (std::getline(stream, line)) {
        if (line.find("List of devices") != std::string::npos || line.empty()) continue;
        
        std::istringstream lineStream(line);
        std::string serial, status;
        if (lineStream >> serial >> status) {
            AdbDevice dev;
            dev.serial = serial;
            dev.isAuthorized = (status == "device");
            if (line.find("model:") != std::string::npos) {
                size_t modelPos = line.find("model:");
                dev.model = line.substr(modelPos + 6, line.find(' ', modelPos) - (modelPos + 6));
            } else {
                dev.model = "Meta Quest (Android)";
            }
            devices.push_back(dev);
        }
    }

    return devices;
}

bool UsbAdbManager::IsQuestConnected() {
    auto devices = GetConnectedDevices();
    for (const auto& d : devices) {
        if (d.isAuthorized) return true;
    }
    return false;
}
