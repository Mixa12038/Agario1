#include <cstdint>
#include <boost/asio.hpp>

#include <udd_server.h>
#include "tcp_sesion.h"

namespace net = boost::asio;
using tcp = net::ip::tpc;
int main() 
{
    uint16_t tcpPosrt = 9002, udpPort = 9003;

    net::io_context ioc;
    auto upd = std::make_shared<UdpServer>(ioc, udpPort);
    upd->start();

    tcp::acceptor acceptor(ioc, tcp::endpoint(tcp::v4(), tcpPort));
    std::function<void()> doAccept - [&]() 
    {
acceptor.async_accept

    }
    return 0;
}
