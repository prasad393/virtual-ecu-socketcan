#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <getopt.h>
#include "can_isotp.hpp"

static std::vector<uint8_t> did_read(uint16_t did)
{
    if (did == 0xF190) { // VIN (17 bytes)
        std::string vin = "PRASAD1234567890"; // 17 chars
        return std::vector<uint8_t>(vin.begin(), vin.end());
    }
    if (did == 0xF187) { // SW version
        std::string sw = "1.0.0";
        return std::vector<uint8_t>(sw.begin(), sw.end());
    }
    return {};
}

static std::vector<uint8_t> uds_handle_request(const std::vector<uint8_t>& req, bool& positive)
{
    positive = false;
    if (req.empty()) return {};
    uint8_t sid = req[0];
    switch (sid) {
        case 0x10: {
            if (req.size() < 2) break;
            uint8_t sub = req[1];
            positive = (sub == 0x01 || sub == 0x03);
            if (positive) return { uint8_t(0x50), sub };
            break;
        }
        case 0x11: {
            if (req.size() < 2) break;
            uint8_t sub = req[1];
            positive = true;
            return { uint8_t(0x51), sub };
        }
        case 0x22: {
            if (req.size() < 3) break;
            uint16_t did = (req[1] << 8) | req[2];
            auto data = did_read(did);
            if (!data.empty()) {
                std::vector<uint8_t> resp;
                resp.push_back(0x62);
                resp.push_back(req[1]);
                resp.push_back(req[2]);
                resp.insert(resp.end(), data.begin(), data.end());
                positive = true;
                return resp;
            } else {
                positive = false;
                return { 0x7F, 0x22, 0x31 }; // requestOutOfRange
            }
        }
        case 0x27: {
            if (req.size() < 2) break;
            uint8_t sub = req[1];
            if (sub % 2 == 1) {
                std::vector<uint8_t> seed = {0x12,0x34,0x56,0x78};
                positive = true;
                std::vector<uint8_t> resp = { uint8_t(0x67), sub };
                resp.insert(resp.end(), seed.begin(), seed.end());
                return resp;
            } else {
                if (req.size() < 6) break;
                std::vector<uint8_t> seed = {0x12,0x34,0x56,0x78};
                std::vector<uint8_t> key(4);
                for (int i=0;i<4;++i) key[i] = seed[i] ^ 0xAA;
                if (std::memcmp(&req[2], key.data(), 4)==0) {
                    positive = true;
                    return { uint8_t(0x67), sub };
                } else {
                    positive = false;
                    return { 0x7F, 0x27, 0x35 }; // invalidKey
                }
            }
        }
        default:
            break;
    }
    return { 0x7F, sid, 0x11 }; // serviceNotSupported
}

int main(int argc, char** argv)
{
    std::string iface = "vcan0";
    uint32_t rx_id = 0x7E8;
    uint32_t tx_id = 0x7E0;

    static struct option long_opts[] = {
        {"iface", required_argument, 0, 'i'},
        {"rx", required_argument, 0, 'r'},
        {"tx", required_argument, 0, 't'},
        {0,0,0,0}
    };
    int opt;
    while ((opt = getopt_long(argc, argv, "", long_opts, nullptr)) != -1) {
        switch (opt) {
            case 'i': iface = optarg; break;
            case 'r': rx_id = std::stoul(optarg, nullptr, 0); break;
            case 't': tx_id = std::stoul(optarg, nullptr, 0); break;
        }
    }

    try {
        IsoTpSocket sock;
        sock.bind(iface, rx_id, tx_id);
        std::cout << "[UDS ECU] listening on " << iface << " rx=0x" << std::hex << rx_id
                  << " tx=0x" << tx_id << std::dec << std::endl;

        while (true) {
            uint8_t buf[4096];
            ssize_t n = sock.recv(buf, sizeof(buf));
            if (n <= 0) continue;

            std::vector<uint8_t> req(buf, buf + n);
            bool pos = false;
            auto resp = uds_handle_request(req, pos);
            sock.send(resp.data(), resp.size());
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
