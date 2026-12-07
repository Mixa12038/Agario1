#pragma once

#include "protocol.hpp"

#include <boost/asio.hpp>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace net = boost::asio;
using tcp = net::ip::tcp;
using udp = net::ip::udp;

class GameClient
{
public:
    GameClient();
    ~GameClient();

    GameClient(const GameClient &) = delete;
    GameClient &operator=(const GameClient &) = delete;

    // �����������. ���������� true, ���� TCP-���������� �����������
    // � ������� Welcome � player_id. UDP-����� ����������� �����.
    bool connect(const std::string &host,
                 std::uint16_t tcp_port,
                 std::uint16_t udp_port);

    void disconnect();

    bool is_connected() const { return connected_.load(); }
    std::uint32_t my_id() const { return my_id_; }

    // ������������� ����������� ��������. ���������������.
    // ���������� �� �������� (������) ������.
    void set_direction(float dx, float dy);

    // ���������� ����� ���������� ��������. ���������������.
    std::vector<CellView> cells() const;

private:
    void io_thread_main();

    // TCP
    void do_tcp_read_header();
    void do_tcp_read_body(std::uint8_t type, std::uint16_t len);
    void handle_tcp_message(std::uint8_t type);
    void tcp_send(std::vector<std::uint8_t> data);

    // UDP
    void do_udp_receive();
    void udp_send_register();

    net::io_context io_;
    std::thread io_thread_;

    tcp::socket tcp_sock_;
    udp::socket udp_sock_;
    udp::endpoint udp_server_ep_;

    std::uint8_t hdr_[3]{};
    std::vector<std::uint8_t> body_;
    std::vector<std::uint8_t> tcp_out_;

    // �������� direction_ � snapshot_
    mutable std::mutex dir_mutex_;
    float dir_x_ = 0.f, dir_y_ = 0.f;
    std::atomic<bool> dir_dirty_{false};

    mutable std::mutex snap_mutex_;
    std::vector<CellView> snapshot_;

    std::uint8_t udp_recv_[65536]{};
    udp::endpoint udp_sender_{};

    std::atomic<bool> connected_{false};
    std::atomic<bool> running_{false};
    std::uint32_t my_id_ = 0;

    std::string server_host_;
    std::uint16_t udp_port_ = 0;
};
