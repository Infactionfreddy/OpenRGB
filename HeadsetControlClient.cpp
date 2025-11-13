/*---------------------------------------------------------*\
| HeadsetControlClient.cpp                                  |
|                                                           |
|   ZeroMQ client for HeadsetControl API integration       |
|                                                           |
|   Date: 2025-11-09                                        |
\*---------------------------------------------------------*/

#include "HeadsetControlClient.h"
#include "LogManager.h"
#include <sstream>
#include <cstring>

HeadsetControlClient::HeadsetControlClient(const std::string& endpoint)
    : endpoint(endpoint), context(nullptr), socket(nullptr), connected(false)
{
}

HeadsetControlClient::~HeadsetControlClient()
{
    Disconnect();
}

bool HeadsetControlClient::Connect()
{
    if (connected)
    {
        return true;
    }

    try
    {
        context = new zmq::context_t(1);
        socket = new zmq::socket_t(*context, ZMQ_COMPAT_REQ);  // Compatible socket type
        
        // Set SHORT timeouts to prevent blocking UI (500ms = 0.5 seconds)
        int timeout = 500; // 500 milliseconds - fast fail if server not available
        ZMQ_COMPAT_SET_SOCKOPT(*socket, ZMQ_COMPAT_RCVTIMEO, timeout);
        ZMQ_COMPAT_SET_SOCKOPT(*socket, ZMQ_COMPAT_SNDTIMEO, timeout);
        
        // Set linger to 0 to prevent hanging on disconnect
        int linger = 0;
        ZMQ_COMPAT_SET_SOCKOPT(*socket, ZMQ_COMPAT_LINGER, linger);
        
        socket->connect(endpoint);
        connected = true;
        
        LOG_INFO("[HeadsetControl] Connected to %s (timeout: %dms)", endpoint.c_str(), timeout);
        return true;
    }
    catch (const zmq::error_t& e)
    {
        LOG_ERROR("[HeadsetControl] Connection failed: %s", e.what());
        Disconnect();
        return false;
    }
}

void HeadsetControlClient::Disconnect()
{
    if (socket)
    {
        socket->close();
        delete socket;
        socket = nullptr;
    }
    
    if (context)
    {
        context->close();
        delete context;
        context = nullptr;
    }
    
    connected = false;
}

std::string HeadsetControlClient::SendRequest(const std::string& request)
{
    if (!connected)
    {
        LOG_DEBUG("[HeadsetControl] Not connected - cannot send request");
        return "";
    }

    try
    {
        // Send request (compatible with all cppzmq versions)
        zmq::message_t req_msg(request.size());
        memcpy(req_msg.data(), request.c_str(), request.size());
        zmq_compat::send(*socket, req_msg, ZMQ_COMPAT_SEND_FLAGS);

        // Receive response (compatible with all cppzmq versions)
        zmq::message_t reply;
        bool success = zmq_compat::recv(*socket, reply, ZMQ_COMPAT_RECV_FLAGS);
        
        if (success && reply.size() > 0)
        {
            std::string response(static_cast<char*>(reply.data()), reply.size());
            return response;
        }
        
        LOG_DEBUG("[HeadsetControl] No response received (timeout after 500ms)");
        return "";
    }
    catch (const zmq::error_t& e)
    {
        // EAGAIN = timeout (expected when server not running)
        if (e.num() == EAGAIN)
        {
            LOG_DEBUG("[HeadsetControl] Request timeout (server not responding)");
        }
        else
        {
            LOG_ERROR("[HeadsetControl] Request failed: %s (errno: %d)", e.what(), e.num());
        }
        return "";
    }
}

bool HeadsetControlClient::ParseResponse(const std::string& response, std::string& status, std::string& data)
{
    // Simple JSON parsing for {"status":"...", "data":"..."}
    size_t status_pos = response.find("\"status\":\"");
    if (status_pos == std::string::npos)
    {
        return false;
    }
    
    status_pos += 10; // Skip "status":"
    size_t status_end = response.find("\"", status_pos);
    if (status_end == std::string::npos)
    {
        return false;
    }
    
    status = response.substr(status_pos, status_end - status_pos);
    
    // Try to find data field
    size_t data_pos = response.find("\"data\":\"");
    if (data_pos != std::string::npos)
    {
        data_pos += 8; // Skip "data":"
        size_t data_end = response.find("\"", data_pos);
        if (data_end != std::string::npos)
        {
            data = response.substr(data_pos, data_end - data_pos);
        }
    }
    
    return true;
}

int HeadsetControlClient::GetBattery()
{
    std::string response = SendRequest("GET_BATTERY");
    if (response.empty())
    {
        return -1;
    }
    
    std::string status, data;
    if (!ParseResponse(response, status, data))
    {
        LOG_ERROR("[HeadsetControl] Failed to parse battery response");
        return -1;
    }
    
    if (status != "OK")
    {
        LOG_ERROR("[HeadsetControl] Battery request failed: %s", data.c_str());
        return -1;
    }
    
    return std::stoi(data);
}

bool HeadsetControlClient::SetLED(unsigned char r, unsigned char g, unsigned char b)
{
    std::ostringstream oss;
    oss << "SET_LED " << (int)r << "," << (int)g << "," << (int)b;
    
    std::string response = SendRequest(oss.str());
    if (response.empty())
    {
        return false;
    }
    
    std::string status, data;
    if (!ParseResponse(response, status, data))
    {
        LOG_ERROR("[HeadsetControl] Failed to parse LED response");
        return false;
    }
    
    if (status != "OK")
    {
        LOG_ERROR("[HeadsetControl] LED request failed: %s", data.c_str());
        return false;
    }
    
    return true;
}

int HeadsetControlClient::GetSidetone()
{
    std::string response = SendRequest("GET_SIDETONE");
    if (response.empty())
    {
        return -1;
    }
    
    std::string status, data;
    if (!ParseResponse(response, status, data))
    {
        LOG_ERROR("[HeadsetControl] Failed to parse sidetone response");
        return -1;
    }
    
    if (status != "OK")
    {
        LOG_ERROR("[HeadsetControl] Sidetone request failed: %s", data.c_str());
        return -1;
    }
    
    return std::stoi(data);
}

bool HeadsetControlClient::SetSidetone(int level)
{
    std::ostringstream oss;
    oss << "SET_SIDETONE " << level;
    
    std::string response = SendRequest(oss.str());
    if (response.empty())
    {
        return false;
    }
    
    std::string status, data;
    if (!ParseResponse(response, status, data))
    {
        LOG_ERROR("[HeadsetControl] Failed to parse sidetone response");
        return false;
    }
    
    if (status != "OK")
    {
        LOG_ERROR("[HeadsetControl] Sidetone set failed: %s", data.c_str());
        return false;
    }
    
    return true;
}

int HeadsetControlClient::GetChatMix()
{
    std::string response = SendRequest("GET_CHATMIX");
    if (response.empty())
    {
        return -1;
    }
    
    std::string status, data;
    if (!ParseResponse(response, status, data))
    {
        LOG_ERROR("[HeadsetControl] Failed to parse chatmix response");
        return -1;
    }
    
    if (status != "OK")
    {
        LOG_ERROR("[HeadsetControl] ChatMix request failed: %s", data.c_str());
        return -1;
    }
    
    return std::stoi(data);
}

bool HeadsetControlClient::SetChatMix(int level)
{
    std::ostringstream oss;
    oss << "SET_CHATMIX " << level;
    
    std::string response = SendRequest(oss.str());
    if (response.empty())
    {
        return false;
    }
    
    std::string status, data;
    if (!ParseResponse(response, status, data))
    {
        LOG_ERROR("[HeadsetControl] Failed to parse chatmix response");
        return false;
    }
    
    if (status != "OK")
    {
        LOG_ERROR("[HeadsetControl] ChatMix set failed: %s", data.c_str());
        return false;
    }
    
    return true;
}

bool HeadsetControlClient::GetInfo(DeviceInfo& info)
{
    std::string response = SendRequest("GET_INFO");
    if (response.empty())
    {
        printf("[HeadsetControl] GetInfo: No response received\n");
        return false;
    }
    
    printf("[HeadsetControl] GetInfo response: %s\n", response.c_str());
    
    std::string status, data;
    if (!ParseResponse(response, status, data))
    {
        printf("[HeadsetControl] GetInfo: Failed to parse response\n");
        LOG_ERROR("[HeadsetControl] Failed to parse info response");
        return false;
    }
    
    printf("[HeadsetControl] GetInfo parsed - status: %s, data: %s\n", status.c_str(), data.c_str());
    
    if (status != "OK")
    {
        printf("[HeadsetControl] GetInfo: Request failed with status: %s\n", status.c_str());
        LOG_ERROR("[HeadsetControl] Info request failed: %s", data.c_str());
        return false;
    }
    
    // Parse data format: "Name=Corsair HS80 RGB,Vendor=1b1c,Product=0a6b"
    // or old format: "vendor:1b1c,product:0a6b,name:Corsair HS80"
    size_t vendor_pos = data.find("Vendor=");
    if (vendor_pos == std::string::npos)
        vendor_pos = data.find("vendor:");
        
    size_t product_pos = data.find("Product=");
    if (product_pos == std::string::npos)
        product_pos = data.find("product:");
        
    size_t name_pos = data.find("Name=");
    if (name_pos == std::string::npos)
        name_pos = data.find("name:");
    
    if (vendor_pos != std::string::npos && product_pos != std::string::npos)
    {
        // Skip "Vendor=" or "vendor:"
        int vendor_skip = (data[vendor_pos] == 'V') ? 7 : 7;
        int product_skip = (data[product_pos] == 'P') ? 8 : 8;
        
        // Find comma after vendor
        size_t vendor_end = data.find(",", vendor_pos);
        size_t product_end = data.find(",", product_pos);
        if (product_end == std::string::npos)
            product_end = data.length();
        
        std::string vendor_str = data.substr(vendor_pos + vendor_skip, (vendor_end - vendor_pos) - vendor_skip);
        std::string product_str = data.substr(product_pos + product_skip, (product_end - product_pos) - product_skip);
        
        printf("[HeadsetControl] Parsing vendor='%s', product='%s'\n", vendor_str.c_str(), product_str.c_str());
        
        info.vendor_id = std::stoul(vendor_str, nullptr, 16);
        info.product_id = std::stoul(product_str, nullptr, 16);
        
        if (name_pos != std::string::npos)
        {
            int name_skip = (data[name_pos] == 'N') ? 5 : 5;
            size_t name_end = data.find(",", name_pos);
            if (name_end == std::string::npos)
                name_end = data.length();
            info.name = data.substr(name_pos + name_skip, (name_end - name_pos) - name_skip);
        }
        
        printf("[HeadsetControl] GetInfo SUCCESS: %s (VID:%04x PID:%04x)\n", 
               info.name.c_str(), info.vendor_id, info.product_id);
        
        return true;
    }
    
    printf("[HeadsetControl] GetInfo: Could not find vendor/product in data\n");
    return false;
}

int HeadsetControlClient::GetStatus()
{
    std::string response = SendRequest("GET_STATUS");
    if (response.empty())
    {
        return -1;
    }
    
    std::string status, data;
    if (!ParseResponse(response, status, data))
    {
        LOG_ERROR("[HeadsetControl] Failed to parse status response");
        return -1;
    }
    
    if (status != "OK")
    {
        LOG_ERROR("[HeadsetControl] Status request failed: %s", data.c_str());
        return -1;
    }
    
    return std::stoi(data);
}

bool HeadsetControlClient::Shutdown()
{
    std::string response = SendRequest("SHUTDOWN");
    if (response.empty())
    {
        return false;
    }
    
    std::string status, data;
    ParseResponse(response, status, data);
    
    Disconnect();
    return status == "OK";
}
