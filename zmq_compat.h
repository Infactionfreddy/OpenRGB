/*---------------------------------------------------------*\
| zmq_compat.h                                              |
|                                                           |
|   ZeroMQ compatibility layer for different cppzmq        |
|   versions (supports 4.0 - 4.10+)                        |
|                                                           |
|   Date: 2025-01-09                                        |
\*---------------------------------------------------------*/

#pragma once

#include "dependencies/cppzmq/zmq.hpp"

/*---------------------------------------------------------*\
| Version Detection                                         |
\*---------------------------------------------------------*/

// CPPZMQ_VERSION format: MAJOR * 10000 + MINOR * 100 + PATCH
// Example: 4.8.1 = 40801
#ifndef CPPZMQ_VERSION
    // If no version macro, assume old version (< 4.3)
    #define CPPZMQ_VERSION 40000
    #warning "cppzmq version unknown, assuming 4.0.0 (consider upgrading)"
#endif

/*---------------------------------------------------------*\
| Socket Type Compatibility                                 |
\*---------------------------------------------------------*/

#if CPPZMQ_VERSION >= 40000
    // Modern API: zmq::socket_type enum (cppzmq >= 4.0)
    #define ZMQ_COMPAT_REQ zmq::socket_type::req
    #define ZMQ_COMPAT_REP zmq::socket_type::rep
#else
    // Legacy API: ZMQ_REQ/ZMQ_REP constants (cppzmq < 4.0)
    #define ZMQ_COMPAT_REQ ZMQ_REQ
    #define ZMQ_COMPAT_REP ZMQ_REP
#endif

/*---------------------------------------------------------*\
| Send/Recv Flags Compatibility                            |
\*---------------------------------------------------------*/

#if CPPZMQ_VERSION >= 40700
    // Modern API: zmq::send_flags enum (cppzmq >= 4.7)
    #define ZMQ_COMPAT_SEND_FLAGS zmq::send_flags::none
    #define ZMQ_COMPAT_RECV_FLAGS zmq::recv_flags::none
    #define ZMQ_COMPAT_SEND_DONTWAIT zmq::send_flags::dontwait
    #define ZMQ_COMPAT_RECV_DONTWAIT zmq::recv_flags::dontwait
#else
    // Legacy API: Integer flags (cppzmq < 4.7)
    #define ZMQ_COMPAT_SEND_FLAGS 0
    #define ZMQ_COMPAT_RECV_FLAGS 0
    #define ZMQ_COMPAT_SEND_DONTWAIT ZMQ_DONTWAIT
    #define ZMQ_COMPAT_RECV_DONTWAIT ZMQ_DONTWAIT
#endif

/*---------------------------------------------------------*\
| Socket Options Compatibility                              |
\*---------------------------------------------------------*/

#if CPPZMQ_VERSION >= 40300
    // Modern API: socket.set(zmq::sockopt::option, value) (cppzmq >= 4.3)
    // Note: In cppzmq 4.x, option names are LOWERCASE (e.g., rcvtimeo, not RCVTIMEO)
    #define ZMQ_COMPAT_SET_SOCKOPT(socket, option, value) \
        (socket).set(zmq::sockopt::option, value)
    
    #define ZMQ_COMPAT_GET_SOCKOPT(socket, option, type) \
        (socket).get(zmq::sockopt::option)
        
    // Helper macros for common options with correct lowercase names
    #define ZMQ_COMPAT_RCVTIMEO rcvtimeo
    #define ZMQ_COMPAT_SNDTIMEO sndtimeo
    #define ZMQ_COMPAT_LINGER linger
#else
    // Legacy API: socket.setsockopt(ZMQ_OPTION, &value, sizeof(value)) (cppzmq < 4.3)
    #define ZMQ_COMPAT_SET_SOCKOPT(socket, option, value) \
        do { \
            int _val = (value); \
            (socket).setsockopt(ZMQ_##option, &_val, sizeof(_val)); \
        } while(0)
    
    #define ZMQ_COMPAT_GET_SOCKOPT(socket, option, type) \
        [&]() { \
            type _val; \
            size_t _size = sizeof(_val); \
            (socket).getsockopt(ZMQ_##option, &_val, &_size); \
            return _val; \
        }()
        
    // For legacy API, these map to uppercase constants
    #define ZMQ_COMPAT_RCVTIMEO RCVTIMEO
    #define ZMQ_COMPAT_SNDTIMEO SNDTIMEO
    #define ZMQ_COMPAT_LINGER LINGER
#endif

/*---------------------------------------------------------*\
| Send/Recv with Flags Compatibility                       |
\*---------------------------------------------------------*/

namespace zmq_compat {

#if CPPZMQ_VERSION >= 40700
    // Modern API: Returns std::optional or zmq::send_result_t
    inline bool send(zmq::socket_t& socket, zmq::message_t& msg, zmq::send_flags flags)
    {
        auto result = socket.send(msg, flags);
        #if CPPZMQ_VERSION >= 40800
            return result.has_value();  // cppzmq 4.8+ returns std::optional
        #else
            return result > 0;           // cppzmq 4.7 returns size_t
        #endif
    }
    
    inline bool recv(zmq::socket_t& socket, zmq::message_t& msg, zmq::recv_flags flags)
    {
        auto result = socket.recv(msg, flags);
        #if CPPZMQ_VERSION >= 40800
            return result.has_value();  // cppzmq 4.8+ returns std::optional
        #else
            return result > 0;           // cppzmq 4.7 returns size_t
        #endif
    }
#else
    // Legacy API: Returns bool
    inline bool send(zmq::socket_t& socket, zmq::message_t& msg, int flags)
    {
        return socket.send(msg, flags);
    }
    
    inline bool recv(zmq::socket_t& socket, zmq::message_t& msg, int flags)
    {
        return socket.recv(&msg, flags);
    }
#endif

    // Convenience wrappers without flags
    inline bool send(zmq::socket_t& socket, zmq::message_t& msg)
    {
        return send(socket, msg, ZMQ_COMPAT_SEND_FLAGS);
    }
    
    inline bool recv(zmq::socket_t& socket, zmq::message_t& msg)
    {
        return recv(socket, msg, ZMQ_COMPAT_RECV_FLAGS);
    }

} // namespace zmq_compat

/*---------------------------------------------------------*\
| Usage Examples                                            |
\*---------------------------------------------------------*/

// Example 1: Create socket with compatible type
// zmq::socket_t socket(context, ZMQ_COMPAT_REQ);

// Example 2: Set socket options
// ZMQ_COMPAT_SET_SOCKOPT(socket, RCVTIMEO, 5000);
// ZMQ_COMPAT_SET_SOCKOPT(socket, SNDTIMEO, 5000);

// Example 3: Send/Recv with flags
// zmq_compat::send(socket, msg, ZMQ_COMPAT_SEND_FLAGS);
// zmq_compat::recv(socket, reply, ZMQ_COMPAT_RECV_FLAGS);

// Example 4: Send/Recv without flags (blocking)
// zmq_compat::send(socket, msg);
// zmq_compat::recv(socket, reply);

/*---------------------------------------------------------*\
| Version Info                                              |
\*---------------------------------------------------------*/

namespace zmq_compat {

inline void print_version()
{
    int major, minor, patch;
    zmq_version(&major, &minor, &patch);
    
    printf("libzmq version: %d.%d.%d\n", major, minor, patch);
    
    #ifdef CPPZMQ_VERSION
        int cpp_major = CPPZMQ_VERSION / 10000;
        int cpp_minor = (CPPZMQ_VERSION % 10000) / 100;
        int cpp_patch = CPPZMQ_VERSION % 100;
        printf("cppzmq version: %d.%d.%d\n", cpp_major, cpp_minor, cpp_patch);
    #else
        printf("cppzmq version: < 4.3.0 (no version macro)\n");
    #endif
}

} // namespace zmq_compat
