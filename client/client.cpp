#include "client.h"

#include <SFML/System.hpp>
#include <chrono>
#include <cstring>
#include <iostream>

GameClient::GameClient()
    : io_(),
      tcp_sock_(io_),
      udp_sock_(io_)
{
}

GameClient::~GameClient()
{
    disconnect();
}

bool GameClient::connect(const std::string &host,
                         std::uint16_t tcp_port,
                         std::uint16_t udp_port)
{
    if (running_.load())
        return false;

    server_host_ = host;
    udp_port_ = udp_port;

    try
    {
        // --- TCP: ������ � ����������� (���������, ���� ��� ��� ������) ---
        tcp::resolver resolver(io_);
        auto endpoints = resolver.resolve(host, std::to_string(tcp_port));
        net::connect(tcp_sock_, endpoints);

        // --- UDP: ��������� ����� (IPv4, ��������� ����) ---
        udp_sock_.open(udp::v4());

        // ������ UDP-��������� �������
        udp::resolver udp_resolver(io_);
        udp_server_ep_ = *udp_resolver.resolve(udp::v4(), host, std::to_string(udp_port)).begin();

        // --- ��������� io-����� ---
        running_.store(true);
        io_thread_ = std::thread([this]
                                 { io_thread_main(); });

        // --- ���������� Join �� TCP ---
        tcp_send(protocol::make_join());

        // --- ��� Welcome � player_id (� ���������) ---
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!connected_.load())
        {
            if (std::chrono::steady_clock::now() > deadline)
            {
                std::cerr << "[client] timeout waiting for Welcome\n";
                disconnect();
                return false;
            }
            sf::sleep(sf::milliseconds(10));
        }
        return true;
    }
    catch (const std::exception &e)
    {
        std::cerr << "[client] connect error: " << e.what() << "\n";
        running_.store(false);
        return false;
    }
}

void GameClient::disconnect()
{
    if (!running_.exchange(false))
    {
        // ���� ���� �� running, ���������� ��������� ������� ������
    }
    boost::system::error_code ec;

    // �������� Leave (best-effort)
    if (connected_.load() && tcp_sock_.is_open())
    {
        boost::system::error_code wec;
        auto leave = protocol::make_leave();
        net::write(tcp_sock_, net::buffer(leave), wec);
    }

    tcp_sock_.shutdown(tcp::socket::shutdown_both, ec);
    tcp_sock_.close(ec);
    udp_sock_.close(ec);

    io_.stop();
    if (io_thread_.joinable())
        io_thread_.join();

    connected_.store(false);
    my_id_ = 0;
}

void GameClient::io_thread_main()
{
    try
    {
        // ��������� ����������� ������ TCP � ���� UDP
        do_tcp_read_header();
        do_udp_receive();

        // ������������� �������� Input (��������, 30 ��)
        auto input_timer = std::make_shared<net::steady_timer>(io_);
        std::function<void()> send_input;
        send_input = [this, input_timer, &send_input]()
        {
            if (!running_.load())
                return;
            input_timer->expires_after(std::chrono::milliseconds(33));
            input_timer->async_wait([this, input_timer, &send_input](boost::system::error_code ec)
                                    {
                if (ec) return;
                if (connected_.load()) {
                    float dx, dy;
                    {
                        std::lock_guard<std::mutex> lk(dir_mutex_);
                        dx = dir_x_;
                        dy = dir_y_;
                    }
                    // ������ ��� � ���� (0,0), ����� ������ ����, ��� ������ ���
                    tcp_send(protocol::make_input(Vector2{dx, dy}));
                }
                send_input(); });
        };
        send_input();

        io_.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << "[client] io error: " << e.what() << "\n";
        running_.store(false);
    }
}

// ---------------- TCP ----------------

void GameClient::tcp_send(std::vector<std::uint8_t> data)
{
    // ������� ���������� ������ � Input ���������, ���������� �� ��������.
    // �� ����� �� ����������� io-�����, ������ async_write � ��������.
    // ��� �������� ���������� ���������� write � ��������� �� �����,
    // ��� ��� �� ���������� � io-������ (����� ������� Join � �� �� �� run()).
    boost::system::error_code ec;
    net::write(tcp_sock_, net::buffer(data), ec);
    if (ec)
    {
        std::cerr << "[client] tcp write error: " << ec.message() << "\n";
        connected_.store(false);
    }
}

void GameClient::do_tcp_read_header()
{
    if (!running_.load())
        return;
    net::async_read(
        tcp_sock_, net::buffer(hdr_, 3),
        [this](boost::system::error_code ec, std::size_t)
        {
            if (ec)
            {
                std::cerr << "[client] tcp read header: " << ec.message() << "\n";
                connected_.store(false);
                return;
            }
            std::uint8_t type = hdr_[0];
            std::uint16_t len = static_cast<std::uint16_t>(hdr_[1] | (hdr_[2] << 8));
            if (len > protocol::kMaxBody)
            {
                std::cerr << "[client] tcp body too big\n";
                connected_.store(false);
                return;
            }
            do_tcp_read_body(type, len);
        });
}

void GameClient::do_tcp_read_body(std::uint8_t type, std::uint16_t len)
{
    body_.resize(len);
    if (len == 0)
    {
        handle_tcp_message(type);
        do_tcp_read_header();
        return;
    }
    net::async_read(
        tcp_sock_, net::buffer(body_),
        [this, type](boost::system::error_code ec, std::size_t)
        {
            if (ec)
            {
                std::cerr << "[client] tcp read body: " << ec.message() << "\n";
                connected_.store(false);
                return;
            }
            handle_tcp_message(type);
            do_tcp_read_header();
        });
}

void GameClient::handle_tcp_message(std::uint8_t type)
{
    using protocol::TcpMsgType;
    auto msg = static_cast<TcpMsgType>(type);

    if (msg == TcpMsgType::Welcome)
    {
        if (auto id = protocol::read_welcome(body_))
        {
            my_id_ = *id;
            connected_.store(true);
            std::cout << "[client] Welcome, player_id=" << my_id_ << "\n";

            // �������������� �� UDP � ��� player_id
            udp_send_register();
        }
        return;
    }
    // ������ ��������� ������->������ �� TCP ���� �� ����������
}

// ---------------- UDP ----------------

void GameClient::udp_send_register()
{
    if (!udp_sock_.is_open())
        return;
    std::uint32_t id = my_id_;
    std::vector<std::uint8_t> pkt(4);
    std::memcpy(pkt.data(), &id, 4);
    boost::system::error_code ec;
    udp_sock_.send_to(net::buffer(pkt), udp_server_ep_, 0, ec);
    if (ec)
    {
        std::cerr << "[client] udp register error: " << ec.message() << "\n";
    }
}

void GameClient::do_udp_receive()
{
    if (!running_.load())
        return;
    udp_sock_.async_receive_from(
        net::buffer(udp_recv_), udp_sender_,
        [this](boost::system::error_code ec, std::size_t n)
        {
            if (ec == net::error::operation_aborted)
                return;
            if (!ec && n > 0)
            {
                auto cells = protocol::read_snapshot(udp_recv_, n);
                {
                    std::lock_guard<std::mutex> lk(snap_mutex_);
                    snapshot_ = std::move(*cells);
                }
            }
            do_udp_receive();
        });
}

// ---------------- Public API ----------------

void GameClient::set_direction(float dx, float dy)
{
    std::lock_guard<std::mutex> lk(dir_mutex_);
    dir_x_ = dx;
    dir_y_ = dy;
}

std::vector<CellView> GameClient::cells() const
{
    std::lock_guard<std::mutex> lk(snap_mutex_);
    return snapshot_;
}