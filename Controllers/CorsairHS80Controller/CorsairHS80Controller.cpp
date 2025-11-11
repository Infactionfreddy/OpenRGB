/*---------------------------------------------------------*\
| CorsairHS80Controller.cpp                                 |
|                                                           |
|   Driver for Corsair HS80 Headset via HeadsetControl     |
|   Now uses ZeroMQ for communication                       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "CorsairHS80Controller.h"
#include "HeadsetControlClient.h"
#include "LogManager.h"
#include <cstdlib>
#include <sstream>
#include <thread>
#include <chrono>

CorsairHS80Controller::CorsairHS80Controller(const std::string& endpoint)
    : zmq_endpoint(endpoint)
    , connected(false)
    , batch_mode(false)
    , colors_changed(false)
    , colors_dirty(false)
    , pending_updates(0)
{
    LOG_INFO("[CorsairHS80Controller] Creating controller with ZeroMQ");
    LOG_INFO("[CorsairHS80Controller] Endpoint: %s", endpoint.c_str());
    
    // Initialize cached colors to black (off)
    for(int zone = 0; zone < 3; zone++)
    {
        for(int channel = 0; channel < 3; channel++)
        {
            cached_colors[zone][channel] = 0;
        }
    }
    
    // Create ZeroMQ client
    zmq_client = std::make_unique<HeadsetControlClient>(endpoint);
    
    // Try to connect
    connected = ConnectToServer();
    
    if(connected)
    {
        // Get device info
        HeadsetControlClient::DeviceInfo info;
        if(zmq_client->GetInfo(info))
        {
            device_name = info.name;
            LOG_INFO("[CorsairHS80Controller] Connected to device: %s (VID: %04x, PID: %04x)", 
                     info.name.c_str(), info.vendor_id, info.product_id);
        }
        else
        {
            device_name = "Corsair HS80 RGB Wireless";
            LOG_WARNING("[CorsairHS80Controller] Could not get device info, using default name");
        }
    }
    else
    {
        device_name = "Corsair HS80 RGB Wireless (Disconnected)";
        LOG_ERROR("[CorsairHS80Controller] Failed to connect to HeadsetControl server");
        LOG_ERROR("[CorsairHS80Controller] Make sure HeadsetControl is running with: headsetcontrol -S");
    }
    
    // Start keepalive thread
    keepalive_running = true;
    keepalive_thread = std::thread(&CorsairHS80Controller::KeepaliveLoop, this);
    
    LOG_INFO("[CorsairHS80Controller] Initialized with ZeroMQ communication");
}

CorsairHS80Controller::~CorsairHS80Controller()
{
    // Stop keepalive thread
    keepalive_running = false;
    if(keepalive_thread.joinable())
    {
        keepalive_thread.join();
    }
    
    // Disconnect ZeroMQ client
    if(zmq_client && connected)
    {
        zmq_client->Disconnect();
    }
    
    LOG_INFO("[CorsairHS80Controller] Destroyed - ZeroMQ connection closed");
}

std::string CorsairHS80Controller::GetDeviceLocation()
{
    return "ZeroMQ: " + zmq_endpoint;
}

std::string CorsairHS80Controller::GetSerialString()
{
    return "HS80-ZMQ";
}

bool CorsairHS80Controller::IsConnected() const
{
    return connected && zmq_client && zmq_client->IsConnected();
}

bool CorsairHS80Controller::ConnectToServer()
{
    if(!zmq_client)
    {
        LOG_ERROR("[CorsairHS80Controller] ZeroMQ client not initialized");
        return false;
    }
    
    LOG_INFO("[CorsairHS80Controller] Attempting to connect to %s", zmq_endpoint.c_str());
    
    if(zmq_client->Connect())
    {
        LOG_INFO("[CorsairHS80Controller] Successfully connected to HeadsetControl server");
        return true;
    }
    else
    {
        LOG_ERROR("[CorsairHS80Controller] Failed to connect to HeadsetControl server");
        return false;
    }
}

void CorsairHS80Controller::SendAllColors()
{
    /*---------------------------------------------------------*\
    | Send all 3 zones via ZeroMQ                              |
    | Skip if colors haven't actually changed since last send  |
    | Uses SET_LED command which sets all zones                |
    \*---------------------------------------------------------*/
    
    if(!connected || !zmq_client)
    {
        LOG_WARNING("[CorsairHS80Controller] Not connected to server, cannot send colors");
        colors_dirty = false;
        return;
    }
    
    // Static variable to remember last sent colors
    static unsigned char last_sent[3][3] = {{255,255,255}, {255,255,255}, {255,255,255}};
    
    // Check if colors actually changed
    bool colors_same = true;
    for(int zone = 0; zone < 3; zone++)
    {
        for(int ch = 0; ch < 3; ch++)
        {
            if(cached_colors[zone][ch] != last_sent[zone][ch])
            {
                colors_same = false;
                break;
            }
        }
        if(!colors_same) break;
    }
    
    if(colors_same)
    {
        LOG_VERBOSE("[CorsairHS80Controller] ⊘ Colors unchanged - skipping send");
        colors_dirty = false;
        return;
    }
    
    // For HS80, we'll send the logo color as the main LED color
    // (You can modify this to send all 3 zones if HeadsetControl server supports it)
    unsigned char r = cached_colors[0][0];
    unsigned char g = cached_colors[0][1];
    unsigned char b = cached_colors[0][2];
    
    LOG_INFO("[CorsairHS80Controller] → Sending LED color via ZeroMQ: RGB(%d,%d,%d)", r, g, b);
    
    if(zmq_client->SetLED(r, g, b))
    {
        LOG_VERBOSE("[CorsairHS80Controller] ✓ LED color updated successfully");
        
        // Remember what we sent
        for(int zone = 0; zone < 3; zone++)
        {
            for(int ch = 0; ch < 3; ch++)
            {
                last_sent[zone][ch] = cached_colors[zone][ch];
            }
        }
    }
    else
    {
        LOG_ERROR("[CorsairHS80Controller] ✗ Failed to send LED color");
        
        // Try to reconnect if we lost connection
        if(!zmq_client->IsConnected())
        {
            LOG_WARNING("[CorsairHS80Controller] Connection lost, attempting to reconnect...");
            connected = ConnectToServer();
        }
    }
    
    colors_dirty = false;
}

void CorsairHS80Controller::SetLEDColor(int zone, unsigned char red, unsigned char green, unsigned char blue)
{
    /*---------------------------------------------------------*\
    | Cache the color for this zone                            |
    | Only send if NOT in batch mode                           |
    \*---------------------------------------------------------*/
    const char* zone_names[] = { "logo", "power", "mic" };
    
    if(zone < 0 || zone > 2)
    {
        LOG_ERROR("[CorsairHS80Controller] Invalid zone: %d", zone);
        return;
    }
    
    // Check if color actually changed
    bool changed = (cached_colors[zone][0] != red || 
                   cached_colors[zone][1] != green || 
                   cached_colors[zone][2] != blue);
    
    if(!changed)
    {
        return; // Skip if color unchanged
    }
    
    // Update cache
    cached_colors[zone][0] = red;
    cached_colors[zone][1] = green;
    cached_colors[zone][2] = blue;
    colors_dirty = true;
    
    // Only send immediately if NOT in batch mode
    if(!batch_mode)
    {
        SendAllColors();
    }
}

void CorsairHS80Controller::BeginBatchUpdate()
{
    batch_mode = true;
    colors_changed = false;
}

void CorsairHS80Controller::EndBatchUpdate()
{
    batch_mode = false;
    
    // Only send if colors actually changed during batch
    if(colors_dirty)
    {
        // Increment pending updates counter
        pending_updates++;
        
        LOG_INFO("[CorsairHS80Controller] Batch complete - update pending (#%d)", (int)pending_updates);
        
        // Small delay to allow multiple rapid updates to coalesce
        // The keepalive thread will handle sending after 75ms of stability
    }
}

void CorsairHS80Controller::KeepaliveLoop()
{
    /*---------------------------------------------------------*\
    | Keepalive thread with debouncing:                        |
    | - Wait 75ms after last update before sending             |
    | - Send keepalive every 25s if idle                       |
    | Ultra-responsive (3x faster than 200ms) while still      |
    | coalescing rapid OpenRGB updates                         |
    \*---------------------------------------------------------*/
    LOG_INFO("[CorsairHS80Controller] Keepalive thread started (ZeroMQ mode)");
    
    int milliseconds_since_update = 0;
    int last_pending_count = 0;
    
    while(keepalive_running)
    {
        // Wait 25ms (40 checks per second for ultra-responsive debouncing)
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        
        if(!keepalive_running) break;
        
        milliseconds_since_update += 25;
        
        // Check if new updates arrived
        int current_pending = pending_updates;
        if(current_pending != last_pending_count)
        {
            // New update arrived, reset timer
            milliseconds_since_update = 0;
            last_pending_count = current_pending;
        }
        
        // Send if colors dirty AND stable for 75ms (3 checks * 25ms)
        // Optimized from 200ms for faster response while still coalescing rapid changes
        if(colors_dirty && milliseconds_since_update >= 75)
        {
            LOG_INFO("[CorsairHS80Controller] Debounce complete - sending coalesced update");
            SendAllColors();
            milliseconds_since_update = 0;
        }
        
        // Keepalive: Send if idle for 25 seconds
        if(!colors_dirty && milliseconds_since_update >= 25000)
        {
            LOG_VERBOSE("[CorsairHS80Controller] Keepalive refresh (25s idle)");
            SendAllColors();
            milliseconds_since_update = 0;
        }
    }
    
    LOG_INFO("[CorsairHS80Controller] Keepalive thread stopped");
}
