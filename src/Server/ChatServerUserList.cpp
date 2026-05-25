#include "SCP/Server/ChatServerUserList.h"

namespace SCP::Server
{
    boost::asio::awaitable<void> ChatServerUserList::AddUser(boost::asio::ip::tcp::socket sock, std::string name)
    {
        auto uuid = boost::uuids::random_generator()();
        auto pair = m_Users.emplace(uuid, std::move(sock), uuid, name, *this);
        auto executor = co_await boost::asio::this_coro::executor;
        boost::asio::co_spawn(executor, BroadcastMessage(name + " connected"), boost::asio::detached);
        co_await pair.first->second.DoRead();
    }

    boost::asio::awaitable<void> ChatServerUserList::RemoveUser(const boost::uuids::uuid& uuid)
    {
        auto it = m_Users.find(uuid);

        if (it == m_Users.end()) { std::runtime_error("could not remove user"); }

        auto executor = co_await boost::asio::this_coro::executor;
        boost::asio::co_spawn(executor, BroadcastMessage(it->second.GetUsername() + " disonnected"), boost::asio::detached);
        m_Users.erase(it);
    }

    boost::asio::awaitable<void> ChatServerUserList::BroadcastMessage(const std::string& msg, const boost::uuids::uuid& userUUID)
    {
        for (auto& user : m_Users)
        {
            if (user.first != userUUID)
            {
                co_await user.second.SendMessage(msg, userUUID);
            }
        }
    }
}