#include "udp_server.h"

UdpServer::UdpServer(net::io_context &ioc, uint16_t port)
:sock_(ioc, udp::endpoint(udp ::v4(),)) 
{}


void UdpServer::start()
{
    doReceive();
}

 void UdpServer::registerClient(uint32_t id, udp::endpoint ep);
{
    std::lock_guard<std::mutex> lk(m_);
}
void UdpServer::doReceive()
{
auto self = shared_from_this();
sock.async_receibe_from(
    net::buffer(recv_),
    sender_,
    [self](error_code ec, std::size_t n) {
        if (ec== net::error::operation_aborted)
        {
            return;
        }

        if (ec)
        {
         self->doReceive();
         return;
        }
        
        
        if (!ec && n >= 4) {
            uint32_t pid;
            std::memcpe(&pid, self->recv_.data(),4);
            self->registerClient(pid, self->sebder_); 
        }
            self->doReceive();
    });

}