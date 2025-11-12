/*---------------------------------------------------------*\
| CorsairHS80ControllerDetect.cpp                           |
|                                                           |
|   Detector for Corsair HS80 Headset via HeadsetControl   |
|   Now uses ZeroMQ for communication                       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "Detector.h"
#include "CorsairHS80Controller.h"
#include "RGBController_CorsairHS80.h"
#include "HeadsetControlClient.h"
#include "LogManager.h"
#include <string>

/*---------------------------------------------------------*\
| Try to connect to HeadsetControl ZeroMQ server            |
| Uses SHORT timeout to prevent blocking                    |
\*---------------------------------------------------------*/
bool CheckHeadsetControlServer(const std::string& endpoint)
{
    HeadsetControlClient test_client(endpoint);
    
    LOG_DEBUG("[CorsairHS80] Quick check: Attempting to connect to HeadsetControl server at %s", endpoint.c_str());
    
    // Connect() now has 500ms timeout - won't block for long
    if(!test_client.Connect())
    {
        LOG_DEBUG("[CorsairHS80] Server not reachable (timeout after 500ms)");
        return false;
    }
    
    // Quick ping test - get device info to verify connection
    HeadsetControlClient::DeviceInfo info;
    if(test_client.GetInfo(info))
    {
        LOG_INFO("[CorsairHS80] Connected to device: %s (VID: %04x, PID: %04x)", 
                 info.name.c_str(), info.vendor_id, info.product_id);
        
        // Check if it's a Corsair device (VID: 0x1b1c)
        if(info.vendor_id == 0x1b1c)
        {
            test_client.Disconnect();
            return true;
        }
        else
        {
            LOG_DEBUG("[CorsairHS80] Connected device is not a Corsair device");
        }
    }
    else
    {
        LOG_DEBUG("[CorsairHS80] Could not get device info from server");
    }
    
    test_client.Disconnect();
    return false;
}

void DetectCorsairHS80Controllers()
{
    static bool already_detected = false;
    static bool server_check_failed = false;
    
    // If already detected, skip completely
    if(already_detected)
    {
        LOG_DEBUG("[CorsairHS80] Already detected - skipping");
        return;
    }
    
    // If server check previously failed, skip for a while to prevent spam
    if(server_check_failed)
    {
        LOG_DEBUG("[CorsairHS80] Server was unavailable in previous check - skipping rescan");
        // TODO: Could add a timer here to retry after X minutes
        return;
    }
    
    LOG_INFO("[CorsairHS80] ===== DETECTOR CALLED (ZeroMQ API Mode) =====");
    
    // Try to connect to HeadsetControl ZeroMQ server (fast 500ms timeout)
    std::string endpoint = "tcp://localhost:5555";
    
    if(!CheckHeadsetControlServer(endpoint))
    {
        LOG_INFO("[CorsairHS80] HeadsetControl server not available (checked via API)");
        LOG_INFO("[CorsairHS80] To enable: Start HeadsetControl with 'headsetcontrol -d 1b1c:0a6b -S'");
        server_check_failed = true; // Mark as failed to skip future rescans
        return;
    }

    LOG_INFO("[CorsairHS80] Corsair HS80 detected via API, creating controller");

    CorsairHS80Controller* controller = new CorsairHS80Controller(endpoint);

    RGBController_CorsairHS80* rgb_controller = new RGBController_CorsairHS80(controller);

    ResourceManager::get()->RegisterRGBController(rgb_controller);
    
    already_detected = true;
    LOG_INFO("[CorsairHS80] Controller registered successfully via ZeroMQ API");
}

REGISTER_DETECTOR("Corsair HS80 RGB Wireless (ZeroMQ)", DetectCorsairHS80Controllers);
