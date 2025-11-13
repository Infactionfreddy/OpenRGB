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
    
    printf("[CorsairHS80] Quick check: Attempting to connect to HeadsetControl server at %s\n", endpoint.c_str());
    LOG_INFO("[CorsairHS80] Quick check: Attempting to connect to HeadsetControl server at %s", endpoint.c_str());
    
    // Connect() now has 500ms timeout - won't block for long
    if(!test_client.Connect())
    {
        printf("[CorsairHS80] Server not reachable (timeout after 500ms)\n");
        LOG_INFO("[CorsairHS80] Server not reachable (timeout after 500ms)");
        return false;
    }
    
    // Quick ping test - get device info to verify connection
    HeadsetControlClient::DeviceInfo info;
    if(test_client.GetInfo(info))
    {
        printf("[CorsairHS80] Connected to device: %s (VID: %04x, PID: %04x)\n", 
                 info.name.c_str(), info.vendor_id, info.product_id);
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
            printf("[CorsairHS80] Connected device is not a Corsair device\n");
            LOG_INFO("[CorsairHS80] Connected device is not a Corsair device");
        }
    }
    else
    {
        printf("[CorsairHS80] Could not get device info from server\n");
        LOG_INFO("[CorsairHS80] Could not get device info from server");
    }
    
    test_client.Disconnect();
    return false;
}

void DetectCorsairHS80Controllers()
{
    static bool already_detected = false;
    
    printf("[CorsairHS80] ===== DETECTOR CALLED (ZeroMQ API Mode) =====\n");
    
    // If already detected, skip completely
    if(already_detected)
    {
        printf("[CorsairHS80] Already detected - skipping\n");
        LOG_DEBUG("[CorsairHS80] Already detected - skipping");
        return;
    }
    
    printf("[CorsairHS80] Starting detection...\n");
    LOG_INFO("[CorsairHS80] ===== DETECTOR CALLED (ZeroMQ API Mode) =====");
    
    // Try to connect to HeadsetControl ZeroMQ server (fast 500ms timeout)
    std::string endpoint = "tcp://localhost:5555";
    
    if(!CheckHeadsetControlServer(endpoint))
    {
        printf("[CorsairHS80] HeadsetControl server not available (checked via API)\n");
        printf("[CorsairHS80] To enable: Start server with 'headsetcontrol -S' in examples/launch_server.bat\n");
        LOG_DEBUG("[CorsairHS80] HeadsetControl server not available (checked via API)");
        LOG_DEBUG("[CorsairHS80] To enable: Start server with 'headsetcontrol -S' in examples/launch_server.bat");
        return; // Exit silently - user can start server later and rescan
    }

    printf("[CorsairHS80] Corsair HS80 detected via API, creating controller\n");
    LOG_INFO("[CorsairHS80] Corsair HS80 detected via API, creating controller");

    CorsairHS80Controller* controller = new CorsairHS80Controller(endpoint);

    RGBController_CorsairHS80* rgb_controller = new RGBController_CorsairHS80(controller);

    ResourceManager::get()->RegisterRGBController(rgb_controller);
    
    already_detected = true;
    printf("[CorsairHS80] Controller registered successfully via ZeroMQ API\n");
    LOG_INFO("[CorsairHS80] Controller registered successfully via ZeroMQ API");
}

REGISTER_DETECTOR("Corsair HS80 RGB Wireless (ZeroMQ)", DetectCorsairHS80Controllers);
