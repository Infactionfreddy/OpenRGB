/*---------------------------------------------------------*\
| RGBController_CorsairHS80.cpp                             |
|                                                           |
|   RGBController for Corsair HS80 Headset                  |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "RGBController_CorsairHS80.h"
#include "LogManager.h"

/**------------------------------------------------------------------*\
    @name Corsair HS80 RGB Wireless
    @category Headset
    @type USB
    @save :x:
    @direct :white_check_mark:
    @effects :x:
    @detectors DetectCorsairHS80Controllers
    @comment 3 RGB zones: Logo, Power Button, Microphone
\*-------------------------------------------------------------------*/

RGBController_CorsairHS80::RGBController_CorsairHS80(CorsairHS80Controller* controller_ptr)
{
    controller              = controller_ptr;

    name                    = "Corsair HS80 RGB Wireless";
    vendor                  = "Corsair";
    type                    = DEVICE_TYPE_HEADSET;
    description             = "Corsair HS80 RGB Wireless Gaming Headset";
    location                = controller->GetDeviceLocation();
    serial                  = controller->GetSerialString();

    mode Direct;
    Direct.name             = "Direct";
    Direct.value            = 0;
    Direct.flags            = MODE_FLAG_HAS_PER_LED_COLOR | MODE_FLAG_HAS_BRIGHTNESS;
    Direct.brightness_min   = 0;
    Direct.brightness_max   = 100;
    Direct.brightness       = 100;
    Direct.color_mode       = MODE_COLORS_PER_LED;
    modes.push_back(Direct);

    SetupZones();
}

RGBController_CorsairHS80::~RGBController_CorsairHS80()
{
    delete controller;
}

void RGBController_CorsairHS80::SetupZones()
{
    /*---------------------------------------------------------*\
    | Zone 0: Logo                                              |
    \*---------------------------------------------------------*/
    zone logo_zone;
    logo_zone.name          = "Logo";
    logo_zone.type          = ZONE_TYPE_SINGLE;
    logo_zone.leds_min      = 1;
    logo_zone.leds_max      = 1;
    logo_zone.leds_count    = 1;
    logo_zone.matrix_map    = NULL;
    zones.push_back(logo_zone);

    led logo_led;
    logo_led.name           = "Logo LED";
    leds.push_back(logo_led);

    /*---------------------------------------------------------*\
    | Zone 1: Power Button                                      |
    \*---------------------------------------------------------*/
    zone power_zone;
    power_zone.name         = "Power Button";
    power_zone.type         = ZONE_TYPE_SINGLE;
    power_zone.leds_min     = 1;
    power_zone.leds_max     = 1;
    power_zone.leds_count   = 1;
    power_zone.matrix_map   = NULL;
    zones.push_back(power_zone);

    led power_led;
    power_led.name          = "Power Button LED";
    leds.push_back(power_led);

    /*---------------------------------------------------------*\
    | Zone 2: Microphone                                        |
    \*---------------------------------------------------------*/
    zone mic_zone;
    mic_zone.name           = "Microphone";
    mic_zone.type           = ZONE_TYPE_SINGLE;
    mic_zone.leds_min       = 1;
    mic_zone.leds_max       = 1;
    mic_zone.leds_count     = 1;
    mic_zone.matrix_map     = NULL;
    zones.push_back(mic_zone);

    led mic_led;
    mic_led.name            = "Microphone LED";
    leds.push_back(mic_led);

    SetupColors();
}

void RGBController_CorsairHS80::ResizeZone(int /*zone*/, int /*new_size*/)
{
    /* Not supported */
}

void RGBController_CorsairHS80::DeviceUpdateLEDs()
{
    /*---------------------------------------------------------*\
    | Batch mode: Update all zones without sending commands    |
    | Send only once at the end to prevent blinking            |
    \*---------------------------------------------------------*/
    LOG_INFO("[RGBController_CorsairHS80] ═══ DeviceUpdateLEDs() START ═══");
    
    controller->BeginBatchUpdate();
    
    for(std::size_t zone_idx = 0; zone_idx < zones.size(); zone_idx++)
    {
        UpdateZoneLEDs(static_cast<int>(zone_idx));
    }
    
    controller->EndBatchUpdate();
    
    LOG_INFO("[RGBController_CorsairHS80] ═══ DeviceUpdateLEDs() END ═══");
}

void RGBController_CorsairHS80::UpdateZoneLEDs(int zone)
{
    if(zone < 0 || zone >= (int)zones.size())
    {
        return;
    }

    /*---------------------------------------------------------*\
    | Get the LED index for this zone                           |
    \*---------------------------------------------------------*/
    unsigned int led_idx = 0;
    for(int i = 0; i < zone; i++)
    {
        led_idx += zones[i].leds_count;
    }

    /*---------------------------------------------------------*\
    | Get the color for the first LED in the zone               |
    \*---------------------------------------------------------*/
    RGBColor color = colors[led_idx];
    
    unsigned char red   = RGBGetRValue(color);
    unsigned char green = RGBGetGValue(color);
    unsigned char blue  = RGBGetBValue(color);

    /*---------------------------------------------------------*\
    | Send color to controller                                  |
    \*---------------------------------------------------------*/
    controller->SetLEDColor(zone, red, green, blue);
}

void RGBController_CorsairHS80::UpdateSingleLED(int led)
{
    /*---------------------------------------------------------*\
    | Find which zone this LED belongs to and use batch mode   |
    | to prevent multiple sends when updating single LEDs      |
    \*---------------------------------------------------------*/
    LOG_INFO("[RGBController_CorsairHS80] ═══ UpdateSingleLED(%d) START ═══", led);
    
    unsigned int total_leds = 0;
    
    controller->BeginBatchUpdate();
    
    for(std::size_t zone_idx = 0; zone_idx < zones.size(); zone_idx++)
    {
        if(led < (int)(total_leds + zones[zone_idx].leds_count))
        {
            UpdateZoneLEDs(static_cast<int>(zone_idx));
            controller->EndBatchUpdate();
            LOG_INFO("[RGBController_CorsairHS80] ═══ UpdateSingleLED(%d) END ═══", led);
            return;
        }
        total_leds += zones[zone_idx].leds_count;
    }
    
    controller->EndBatchUpdate();
    LOG_INFO("[RGBController_CorsairHS80] ═══ UpdateSingleLED(%d) END (not found) ═══", led);
}

void RGBController_CorsairHS80::DeviceUpdateMode()
{
    /* Only Direct mode is supported */
}
