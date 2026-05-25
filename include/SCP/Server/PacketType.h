#ifndef SCP_SERVER_PACKETTYPE_H
#define SCP_SERVER_PACKETTYPE_H

#include <cstdint>

namespace SCP::Server
{
    enum class PacketType : std::uint16_t
    {
        None = 0,
        ServerMessage = 1,
        UserMessage = 2
    };
}

#endif