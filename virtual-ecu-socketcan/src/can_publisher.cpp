#include <iostream>
#include <chrono>
#include <thread>
#include <vector>
#include <string>
#include <cstring>
#include <getopt.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <sys/socket.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "dbc/parser.cpp"

static int open_raw(const std::string& iface) {
    int fd = ::socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (fd < 0) throw std::runtime_error("socket CAN_RAW failed");
    struct ifreq ifr{};
    std::strncpy(ifr.ifr_name, iface.c_str(), IFNAMSIZ-1);
    if (ioctl(fd, SIOCGIFINDEX, &ifr) < 0) { ::close(fd); throw std::runtime_error("ioctl ifindex failed"); }
    struct sockaddr_can addr{};
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) { ::close(fd); throw std::runtime_error("bind raw CAN failed"); }
    return fd;
}

int main(int argc, char** argv)
{
    std::string iface="vcan0";
    std::string dbc_path="src/dbc/demo.dbc";
    std::string msg_name="DemoMessage";
    int period_ms=100;

    static struct option long_opts[] = {
        {"iface", required_argument, 0, 'i'},
        {"dbc", required_argument, 0, 'd'},
        {"msg", required_argument, 0, 'm'},
        {"period", required_argument, 0, 'p'},
        {0,0,0,0}
    };
    int opt;
    while ((opt = getopt_long(argc, argv, "", long_opts, nullptr)) != -1) {
        switch (opt) {
            case 'i': iface=optarg; break;
            case 'd': dbc_path=optarg; break;
            case 'm': msg_name=optarg; break;
            case 'p': period_ms=std::stoi(optarg); break;
        }
    }

    DBC dbc = parse_dbc(dbc_path);
    auto it = dbc.byName.find(msg_name);
    if (it == dbc.byName.end()) {
        std::cerr << "Message " << msg_name << " not found in DBC\n";
        return 1;
    }

    int fd = open_raw(iface);
    std::cout << "[Publisher] iface=" << iface << " id=0x" << std::hex << it->second.id << std::dec
              << " period=" << period_ms << "ms\n";

    double t=0.0;
    while (true) {
        double speed = 50.0 + 10.0*std::sin(t);
        double temp  = 25.0 + 5.0*std::cos(t*0.7);
        auto payload = build_demo_payload(speed, temp, dbc);

        struct can_frame fr{};
        fr.can_id = it->second.id;
        fr.can_dlc = 8;
        std::memcpy(fr.data, payload.data(), 8);

        if (::write(fd, &fr, sizeof(fr)) < 0) perror("write");
        std::this_thread::sleep_for(std::chrono::milliseconds(period_ms));
        t += 0.05;
    }
    ::close(fd);
    return 0;
}
