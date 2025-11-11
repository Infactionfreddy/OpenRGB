/*---------------------------------------------------------*\
| HeadsetControlClient.h                                    |
|                                                           |
|   ZeroMQ client for HeadsetControl API integration       |
|                                                           |
|   Date: 2025-11-09                                        |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include "zmq_compat.h"  // Compatibility layer for different cppzmq versions

class HeadsetControlClient
{
public:
    HeadsetControlClient(const std::string& endpoint = "tcp://localhost:5555");
    ~HeadsetControlClient();

    // Connection management
    bool Connect();
    void Disconnect();
    bool IsConnected() const { return connected; }

    // Battery
    int GetBattery();

    // LED Control
    bool SetLED(unsigned char r, unsigned char g, unsigned char b);

    // Sidetone
    int GetSidetone();
    bool SetSidetone(int level);

    // Chat Mix
    int GetChatMix();
    bool SetChatMix(int level);

    // Device Info
    struct DeviceInfo {
        unsigned int vendor_id;
        unsigned int product_id;
        std::string name;
    };
    bool GetInfo(DeviceInfo& info);

    // Status
    int GetStatus();

    // Shutdown server
    bool Shutdown();

private:
    std::string endpoint;
    zmq::context_t* context;
    zmq::socket_t* socket;
    bool connected;

    // Helper methods
    std::string SendRequest(const std::string& request);
    bool ParseResponse(const std::string& response, std::string& status, std::string& data);
};
