#ifndef NETWORKING_ICHANNEL_H
#define NETWORKING_ICHANNEL_H

#include "Server.h"
#include <string>

namespace networking {

    class IChannel {
        public: 
            virtual ~IChannel() = default;
            virtual void send(std::string message) = 0;
            virtual void disconnect() = 0;
            virtual Connection getConnection() const noexcept = 0;
    };
}

#endif