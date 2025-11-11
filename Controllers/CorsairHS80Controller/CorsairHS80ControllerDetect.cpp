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
\*---------------------------------------------------------*/
bool CheckHeadsetControlServer(const std::string& endpoint)
{
    HeadsetControlClient test_client(endpoint);
    
    LOG_INFO("[CorsairHS80] Attempting to connect to HeadsetControl server at %s", endpoint.c_str());
    
    if(!test_client.Connect())
    {
        LOG_WARNING("[CorsairHS80] Could not connect to HeadsetControl server");
        LOG_WARNING("[CorsairHS80] Make sure HeadsetControl is running: headsetcontrol -S");
        return false;
    }
    
    // Get device info to verify it's an HS80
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
            LOG_INFO("[CorsairHS80] Connected device is not a Corsair device");
        }
    }
    else
    {
        LOG_WARNING("[CorsairHS80] Could not get device info from server");
    }
    
    test_client.Disconnect();
    return false;
}

void DetectCorsairHS80Controllers()
{
    static bool already_detected = false;
    
    if(already_detected)
    {
        LOG_INFO("[CorsairHS80] Already detected - skipping duplicate registration");
        return;
    }
    
    LOG_INFO("[CorsairHS80] ===== DETECTOR CALLED (ZeroMQ Mode) =====");
    
    // Try to connect to HeadsetControl ZeroMQ server
    std::string endpoint = "tcp://localhost:5555";
    
    if(!CheckHeadsetControlServer(endpoint))
    {
        LOG_INFO("[CorsairHS80] HeadsetControl server not available or not running");
        LOG_INFO("[CorsairHS80] Start the server with: headsetcontrol -d 1b1c:0a6b -S");
        return;
    }

    LOG_INFO("[CorsairHS80] Corsair HS80 detected via ZeroMQ, creating controller");

    CorsairHS80Controller* controller = new CorsairHS80Controller(endpoint);

    RGBController_CorsairHS80* rgb_controller = new RGBController_CorsairHS80(controller);

    ResourceManager::get()->RegisterRGBController(rgb_controller);
    
    already_detected = true;
    LOG_INFO("[CorsairHS80] Controller registered successfully");
}

REGISTER_DETECTOR("Corsair HS80 RGB Wireless (ZeroMQ)", DetectCorsairHS80Controllers);
