#include "tcp_sesion.h"

TcpSession::TcpSession(tcp::socket sokc, UpdServer &udp)
:sock_(std::move(sock)), udp_(udp)
{}


void TcpSession             