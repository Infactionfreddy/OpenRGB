// Beispiel: HeadsetControl ZeroMQ Client Verwendung in OpenRGB
// Diese Datei zeigt, wie der HeadsetControlClient in OpenRGB verwendet werden kann

#include "HeadsetControlClient.h"
#include "LogManager.h"
#include <thread>
#include <chrono>

class HeadsetControlIntegration
{
private:
    HeadsetControlClient* client;
    bool connected;

public:
    HeadsetControlIntegration()
        : client(nullptr), connected(false)
    {
        client = new HeadsetControlClient("tcp://localhost:5555");
    }

    ~HeadsetControlIntegration()
    {
        if (client)
        {
            client->Disconnect();
            delete client;
        }
    }

    bool Initialize()
    {
        if (!client->Connect())
        {
            LOG_ERROR("[HeadsetControl] Failed to connect to HeadsetControl server");
            return false;
        }

        connected = true;
        
        // Get device info
        HeadsetControlClient::DeviceInfo info;
        if (client->GetInfo(info))
        {
            LOG_INFO("[HeadsetControl] Connected to: %s (VID: %04x, PID: %04x)", 
                     info.name.c_str(), info.vendor_id, info.product_id);
        }

        return true;
    }

    // Synchronize LED color with headset
    void SyncLEDColor(unsigned char r, unsigned char g, unsigned char b)
    {
        if (!connected) return;

        if (client->SetLED(r, g, b))
        {
            LOG_VERBOSE("[HeadsetControl] LED color updated: RGB(%d, %d, %d)", r, g, b);
        }
        else
        {
            LOG_ERROR("[HeadsetControl] Failed to set LED color");
        }
    }

    // Get battery level for display in OpenRGB
    int GetBatteryLevel()
    {
        if (!connected) return -1;

        int battery = client->GetBattery();
        if (battery >= 0)
        {
            LOG_VERBOSE("[HeadsetControl] Battery level: %d%%", battery);
        }
        
        return battery;
    }

    // Adjust sidetone based on user preference
    void SetSidetone(int level)
    {
        if (!connected) return;

        if (level < 0 || level > 128)
        {
            LOG_ERROR("[HeadsetControl] Invalid sidetone level: %d (must be 0-128)", level);
            return;
        }

        if (client->SetSidetone(level))
        {
            LOG_INFO("[HeadsetControl] Sidetone set to: %d", level);
        }
        else
        {
            LOG_ERROR("[HeadsetControl] Failed to set sidetone");
        }
    }

    int GetSidetone()
    {
        if (!connected) return -1;
        
        return client->GetSidetone();
    }
};

// Beispiel für Integration in einen OpenRGB Controller
class ExampleHeadsetController
{
private:
    HeadsetControlIntegration* headset_control;

public:
    ExampleHeadsetController()
    {
        headset_control = new HeadsetControlIntegration();
    }

    ~ExampleHeadsetController()
    {
        delete headset_control;
    }

    void Initialize()
    {
        if (headset_control->Initialize())
        {
            LOG_INFO("[HeadsetController] Headset control initialized successfully");
            
            // Initial sync
            UpdateLEDs();
            
            // Query battery
            int battery = headset_control->GetBatteryLevel();
            if (battery >= 0)
            {
                LOG_INFO("[HeadsetController] Current battery: %d%%", battery);
            }
        }
        else
        {
            LOG_WARNING("[HeadsetController] HeadsetControl server not available. LEDs will not sync to headset.");
        }
    }

    void UpdateLEDs()
    {
        // Example: Set headset LEDs to match current OpenRGB color
        // In reality, you would get this from OpenRGB's current state
        unsigned char r = 255;
        unsigned char g = 0;
        unsigned char b = 255;

        headset_control->SyncLEDColor(r, g, b);
    }

    void OnColorChanged(unsigned char r, unsigned char g, unsigned char b)
    {
        // Called when OpenRGB changes the color
        headset_control->SyncLEDColor(r, g, b);
    }
};

// Beispiel Main-Funktion (nur zur Demonstration)
/*
int main()
{
    ExampleHeadsetController controller;
    controller.Initialize();

    // Beispiel: Farben durchlaufen
    for (int i = 0; i < 360; i += 10)
    {
        // HSV zu RGB Konvertierung (vereinfacht)
        unsigned char r = (unsigned char)(127.5 * (1 + sin(i * 3.14159 / 180)));
        unsigned char g = (unsigned char)(127.5 * (1 + sin((i + 120) * 3.14159 / 180)));
        unsigned char b = (unsigned char)(127.5 * (1 + sin((i + 240) * 3.14159 / 180)));

        controller.OnColorChanged(r, g, b);
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return 0;
}
*/
