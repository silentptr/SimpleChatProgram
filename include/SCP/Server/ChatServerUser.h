#ifndef SCP_SERVER_CHATSERVERUSER_H
#define SCP_SERVER_CHATSERVERUSER_H

#include <string>

#include <boost/asio.hpp>
#include <boost/uuid.hpp>
#include <boost/endian.hpp>

#include "SCP/Server/PacketType.h"

namespace SCP::Server
{
    class ChatServerUserList;

    class ChatServerUser
    {
    private:
        boost::asio::ip::tcp::socket m_Socket;
        boost::uuids::uuid m_UUID;
        std::string m_Username;
        ChatServerUserList& m_UserList;
        unsigned char m_ReadBuffer[65535];
        unsigned char m_WriteBuffer[65535];
    public:
        ChatServerUser(boost::asio::ip::tcp::socket sock, boost::uuids::uuid uid, std::string name, ChatServerUserList& userList)
        : m_Socket(std::move(sock)), m_UUID(std::move(uid)), m_Username(std::move(name)), m_UserList(userList) { }
        ~ChatServerUser() noexcept;

        const std::string& GetUsername() const noexcept { return m_Username; }

        boost::asio::awaitable<void> DoRead();
        boost::asio::awaitable<void> SendMessage(const std::string&, const boost::uuids::uuid&);
    };
}

#endif