#ifndef SCP_SERVER_CHATSERVERUSERLIST_H
#define SCP_SERVER_CHATSERVERUSERLIST_H

#include <boost/unordered_map.hpp>
#include <boost/uuid.hpp>
#include <boost/asio.hpp>

#include "SCP/Server/ChatServerUser.h"

namespace SCP::Server
{
    class ChatServerUserList
    {
    private:
        boost::unordered_map<boost::uuids::uuid, ChatServerUser> m_Users;
    public:
        boost::asio::awaitable<void> AddUser(boost::asio::ip::tcp::socket, std::string);
        boost::asio::awaitable<void> RemoveUser(const boost::uuids::uuid&);
        boost::asio::awaitable<void> BroadcastMessage(const std::string&, const boost::uuids::uuid& userUUID = boost::uuids::nil_uuid());
        void Clear() { m_Users.clear(); }
    };
}

#endif