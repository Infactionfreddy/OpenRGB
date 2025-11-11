/*---------------------------------------------------------*\
| CorsairHS80Controller.h                                   |
|                                                           |
|   Driver for Corsair HS80 Headset via HeadsetControl     |
|   Now uses ZeroMQ for communication                       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <memory>

// Forward declaration
class HeadsetControlClient;

class CorsairHS80Controller
{
public:
    CorsairHS80Controller(const std::string& endpoint = "tcp://localhost:5555");
    ~CorsairHS80Controller();

    std::string GetDeviceLocation();
    std::string GetSerialString();
    bool IsConnected() const;
    
    void SetLEDColor(int zone, unsigned char red, unsigned char green, unsigned char blue);
    void BeginBatchUpdate();  // Start batching zone updates
    void EndBatchUpdate();    // Send all cached colors at once

private:
    std::unique_ptr<HeadsetControlClient> zmq_client;
    std::string     device_name;
    std::string     zmq_endpoint;
    bool            connected;
    
    // Cached RGB values for all 3 zones (Logo, Power, Mic)
    unsigned char   cached_colors[3][3];  // [zone][rgb]
    bool            batch_mode;           // True during multi-zone updates
    bool            colors_changed;       // True if colors were updated
    
    // Keepalive thread to prevent hardware mode fallback
    std::thread     keepalive_thread;
    std::atomic<bool> keepalive_running;
    std::atomic<bool> colors_dirty;      // True if colors need sending
    std::atomic<int>  pending_updates;   // Count pending updates for debounce
    
    void SendAllColors();  // Send all 3 zones via ZeroMQ
    void KeepaliveLoop();  // Periodic color refresh
    bool ConnectToServer(); // Connect to HeadsetControl ZMQ server
};
