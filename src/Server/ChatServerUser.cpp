#include "SCP/Server/ChatServerUser.h"
#include "SCP/Server/ChatServerUserList.h"

#define SILENT_CLOSE_SOCK(sock) try{sock.shutdown(boost::asio::socket_base::shutdown_both);}catch(...){}try{sock.close();}catch(...){}

namespace SCP::Server
{
    ChatServerUser::~ChatServerUser() noexcept
    {
        SILENT_CLOSE_SOCK(m_Socket)
    }

    boost::asio::awaitable<void> ChatServerUser::DoRead()
    {
        while (true)
        {
            auto [packetTypeError, packetRead] = co_await m_Socket.async_read_some(boost::asio::buffer(m_ReadBuffer, 2), boost::asio::as_tuple(boost::asio::use_awaitable));

            if (packetTypeError != boost::system::errc::success || packetRead != 2)
            {
                break;
            }

            PacketType packetType = static_cast<PacketType>(boost::endian::load_big_u16(m_ReadBuffer));
            bool validPacket = false;

            switch (packetType)
            {
                case PacketType::ServerMessage:
                    {
                        auto [lenError, lenRead] = co_await m_Socket.async_read_some(boost::asio::buffer(m_ReadBuffer, 2), boost::asio::as_tuple(boost::asio::use_awaitable));

                        if (lenError != boost::system::errc::success || lenRead != 2) { break; }

                        std::uint16_t msgLen = boost::endian::load_big_u16(m_ReadBuffer);

                        if (msgLen == 0) { break; }

                        auto [msgError, msgRead] = co_await m_Socket.async_read_some(boost::asio::buffer(m_ReadBuffer, msgLen), boost::asio::as_tuple(boost::asio::use_awaitable));

                        if (msgError != boost::system::errc::success || msgRead != msgLen) { break; }

                        std::string serverMsg(reinterpret_cast<char*>(m_ReadBuffer), msgLen);
                        co_await m_UserList.BroadcastMessage(serverMsg);
                        validPacket = true;
                        break;
                    }
                case PacketType::UserMessage:
                    {
                        auto [packetInfoError, packetInfoRead] = co_await m_Socket.async_read_some(boost::asio::buffer(m_ReadBuffer, 18), boost::asio::as_tuple(boost::asio::use_awaitable));

                        if (packetInfoError != boost::system::errc::success || packetInfoRead != 18) { break; }

                        std::uint16_t msgLen = boost::endian::load_big_u16(m_ReadBuffer);
                        boost::uuids::uuid userUUID;
                        std::memcpy(userUUID.data(), m_ReadBuffer + 2, 16);

                        auto [msgError, msgRead] = co_await m_Socket.async_read_some(boost::asio::buffer(m_ReadBuffer, msgLen), boost::asio::as_tuple(boost::asio::use_awaitable));

                        if (msgError != boost::system::errc::success || msgRead != msgLen) { break; }

                        std::string serverMsg(reinterpret_cast<char*>(m_ReadBuffer), msgLen);
                        co_await m_UserList.BroadcastMessage(serverMsg, userUUID);
                        validPacket = true;
                        break;
                    }
            }

            if (!validPacket) { break; }
        }

        co_await m_UserList.RemoveUser(m_UUID);
    }

    boost::asio::awaitable<void> ChatServerUser::SendMessage(const std::string& msg, const boost::uuids::uuid& sender)
    {
        if (sender.is_nil())
        {
            boost::endian::store_big_u16(m_WriteBuffer, msg.length());
            std::memcpy(m_WriteBuffer, msg.data(), msg.length());
            auto [error, write] = co_await boost::asio::async_write(m_Socket, boost::asio::buffer(m_WriteBuffer, 2 + msg.length()), boost::asio::as_tuple(boost::asio::use_awaitable));

            if (error != boost::system::errc::success || write != 2 + msg.length())
            {
                SILENT_CLOSE_SOCK(m_Socket)
            }
        }
        else
        {
            boost::endian::store_big_u16(m_WriteBuffer, msg.length());
            std::memcpy(m_WriteBuffer + 2, sender.data(), 16);
            std::memcpy(m_WriteBuffer + 2 + 16, msg.data(), msg.length());
            auto [error, write] = co_await boost::asio::async_write(m_Socket, boost::asio::buffer(m_WriteBuffer, 2 + 16 + msg.length()), boost::asio::as_tuple(boost::asio::use_awaitable));

            if (error != boost::system::errc::success || write != 2 + 16 + msg.length())
            {
                SILENT_CLOSE_SOCK(m_Socket)
            }
        }
    }
}