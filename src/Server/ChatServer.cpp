#include "SCP/Server/ChatServer.h"

// references:
// https://www.boost.org/doc/libs/1_88_0/doc/html/boost_asio/example/cpp20/coroutines/echo_server.cpp

#define SILENT_CLOSE_SOCK(sock) try{sock.shutdown(boost::asio::socket_base::shutdown_both);}catch(...){}try{sock.close();}catch(...){}

namespace SCP::Server
{
    // boost::asio::awaitable<void> Client::SendMessage(std::string msg)
    // {
    //     std::unique_ptr<unsigned char[]> buffer = std::make_unique<unsigned char[]>(65535+2);
    //     boost::endian::store_big_u16(buffer.get(), msg.size());
    //     std::memcpy(buffer.get() + 2, msg.c_str(), std::clamp(msg.size(), static_cast<std::size_t>(1), static_cast<std::size_t>(65535)));
    //     co_await boost::asio::async_write(m_Socket, boost::asio::buffer(buffer.get(), msg.size() + 2), boost::asio::use_awaitable);
    // }

    // std::shared_ptr<Client> Client::Create(std::shared_ptr<ChatRoom> cr, boost::uuids::uuid uuid, std::string name, boost::asio::ip::tcp::socket s)
    // {
    //     return std::make_shared<Client>(Private(), cr, uuid, name, std::move(s));
    // }

    // boost::asio::awaitable<void> ChatRoom::CreateClient(boost::asio::ip::tcp::socket sock, std::string name)
    // {
    //     auto uuid = boost::uuids::random_generator()();
    //     auto [error, write] = co_await boost::asio::async_write(sock, boost::asio::buffer(uuid.data(), uuid.size()), boost::asio::as_tuple(boost::asio::use_awaitable));

    //     if (error != boost::system::errc::success || write != uuid.size())
    //     {
    //         SILENT_CLOSE_SOCK(sock)
            
    //         co_return;
    //     }

    //     auto client = Client::Create(shared_from_this(), uuid, std::move(name), std::move(sock));
    //     m_Clients[uuid] = client;
    //     auto executor = co_await boost::asio::this_coro::executor;
    //     boost::asio::co_spawn(executor, BroadcastMessage(client->GetUsername() + " connected"), boost::asio::detached);
    //     co_await client->DoRead();
    // }

    // boost::asio::awaitable<void> ChatRoom::RemoveClient(const boost::uuids::uuid& uuid)
    // {
    //     auto client = m_Clients[uuid];
    //     m_Clients.erase(uuid);
    //     auto executor = co_await boost::asio::this_coro::executor;
    //     boost::asio::co_spawn(executor, BroadcastMessage(client->GetUsername() + " disconnected"), boost::asio::detached);
    // }

    // boost::asio::awaitable<void> ChatRoom::BroadcastMessage(std::string msg)
    // {
    //     m_ChatServer->OnChatMessage(msg);
        
    //     for (auto& c : m_Clients)
    //     {
    //         co_await c.second->SendMessage(msg);
    //     }
    // }

    ChatServer::ChatServer() : m_IOCtx(1), m_Running(false), m_Acceptor(m_IOCtx) { }

    ChatServer::~ChatServer() noexcept { Stop(); }

    void ChatServer::Start(std::uint16_t port)
    {
        bool expected = false;

        if (m_Running.compare_exchange_strong(expected, true))
        {
            throw std::runtime_error("server is already running");
        }

        m_Port = port;
        boost::asio::ip::tcp::endpoint endpoint = {boost::asio::ip::tcp::v4(), m_Port};
        boost::system::error_code ec;
        m_Acceptor.open(endpoint.protocol(), ec);

        if (ec != boost::system::errc::success)
        {
            m_Running = false;
            throw std::runtime_error("couldn't start server: " + ec.message());
        }

        m_Acceptor.bind(endpoint, ec);

        if (ec != boost::system::errc::success)
        {
            m_Running = false;
            throw std::runtime_error("couldn't start server: " + ec.message());
        }

        m_Acceptor.listen();
        m_UserList.Clear();
        DoAccept();
        m_ServerThread = std::jthread([&](){ m_IOCtx.restart(); m_IOCtx.run(); });
        OnServerStart();
    }

    void ChatServer::Stop() noexcept
    {
        bool expected = true;

        if (m_Running.compare_exchange_strong(expected, false))
        {
            m_UserList.Clear();
            try{m_Acceptor.close();}catch(...){}
            m_IOCtx.stop();
        }
    }

    void ChatServer::DoAccept()
    {
        m_Acceptor.async_accept([this](const boost::system::error_code& error, boost::asio::ip::tcp::socket sock)
        {
            if (!error)
            {
                boost::asio::co_spawn(m_IOCtx, HandleConn(std::move(sock)), boost::asio::detached);
            }

            if (m_Running)
            {
                DoAccept();
            }
        });
    }

    boost::asio::awaitable<void> ChatServer::HandleConn(boost::asio::ip::tcp::socket sock)
    {
        char buffer[28];
        auto [headerError, headerRead] = co_await sock.async_read_some(boost::asio::buffer(buffer), boost::asio::as_tuple(boost::asio::use_awaitable));

        if (headerError != boost::system::errc::success || headerRead != 28 || std::memcmp(m_Header, buffer, 8) != 0)
        {
            SILENT_CLOSE_SOCK(sock)
            co_return;
        }

        std::string name(buffer + sizeof(m_Header));
        auto uuid = boost::uuids::random_generator()();
        auto [error, write] = co_await boost::asio::async_write(sock, boost::asio::buffer(uuid.data(), uuid.size()), boost::asio::as_tuple(boost::asio::use_awaitable));

        if (error != boost::system::errc::success || write != uuid.size())
        {
            SILENT_CLOSE_SOCK(sock)
            co_return;
        }

        m_UserList.AddUser(std::move(sock), name);
        // auto pair = m_Users.emplace(uuid, std::move(sock), uuid, name, m_Users);
        // auto executor = co_await boost::asio::this_coro::executor;
        // boost::asio::co_spawn(executor, BroadcastMessage(uuid, name, name + " connected"), boost::asio::detached);
        // co_await pair.first->second.DoRead();
    }

    // boost::asio::awaitable<void> ChatServer::BroadcastMessage(const boost::uuids::uuid& uuid, const std::string& username, const std::string& msg)
    // {
    //     std::string chatMsg = username + ": " + msg;
    //     OnChatMessage(chatMsg);

    //     for (auto& user : m_Users)
    //     {
    //         co_await user.second.SendMessage(chatMsg);
    //     }
    // }
}