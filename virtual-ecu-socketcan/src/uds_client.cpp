#include <iostream>
#include <vector>
#include <string>
#include <getopt.h>
#include "can_isotp.hpp"

static void send_and_print(IsoTpSocket& s, const std::vector<uint8_t>& req) {
    s.send(req.data(), req.size());
    uint8_t buf[4096];
    ssize_t n = s.recv(buf, sizeof(buf));
    if (n > 0) {
        std::cout << "Response (" << n << " bytes): ";
        for (ssize_t i=0;i<n;++i) std::cout << std::hex << std::uppercase << (int)buf[i] << " ";
        std::cout << std::dec << "\n";
        if (n > 3 && buf[0] == 0x62) {
            std::string tail(reinterpret_cast<char*>(buf+3), reinterpret_cast<char*>(buf+n));
            std::cout << "ASCII: " << tail << "\n";
        }
    } else {
        std::cout << "No response\n";
    }
}

int main(int argc, char** argv) {
    std::string iface="vcan0";
    uint32_t rx_id=0x7E0;
    uint32_t tx_id=0x7E8;
    uint16_t did = 0xF190;
    bool do22=false;
    static struct option long_opts[] = {
        {"iface", required_argument, 0, 'i'},
        {"rx", required_argument, 0, 'r'},
        {"tx", required_argument, 0, 't'},
        {"22", required_argument, 0, 'd'},
        {0,0,0,0}
    };
    int opt;
    while ((opt = getopt_long(argc, argv, "", long_opts, nullptr)) != -1) {
        switch (opt) {
            case 'i': iface = optarg; break;
            case 'r': rx_id = std::stoul(optarg, nullptr, 0); break;
            case 't': tx_id = std::stoul(optarg, nullptr, 0); break;
            case 'd': did = std::stoul(optarg, nullptr, 0); do22=true; break;
        }
    }
    try {
        IsoTpSocket s; s.bind(iface, rx_id, tx_id);
        if (do22) {
            std::vector<uint8_t> req = { 0x22, uint8_t((did>>8)&0xFF), uint8_t(did&0xFF) };
            send_and_print(s, req);
        } else {
            std::vector<uint8_t> dsc = {0x10, 0x03};
            send_and_print(s, dsc);
            std::vector<uint8_t> vin = {0x22, 0xF1, 0x90};
            send_and_print(s, vin);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
