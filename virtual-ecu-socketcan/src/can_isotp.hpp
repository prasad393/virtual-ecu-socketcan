#pragma once
#include <string>
#include <stdexcept>
#include <linux/can.h>
#include <linux/can/isotp.h>
#include <linux/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>
#include <unistd.h>
#include <cstring>

struct IsoTpSocket {
    int fd = -1;
    IsoTpSocket() = default;
    ~IsoTpSocket(){ if(fd>=0) ::close(fd); }

    void bind(const std::string& iface, uint32_t rx_id, uint32_t tx_id) {
        fd = ::socket(PF_CAN, SOCK_DGRAM, CAN_ISOTP);
        if (fd < 0) throw std::runtime_error("socket CAN_ISOTP failed");

        struct can_isotp_options opts {};
        opts.flags = CAN_ISOTP_RX_PADDING | CAN_ISOTP_TX_PADDING;
        opts.txpad_content = 0x00;
        opts.rxpad_content = 0x00;
        if (::setsockopt(fd, SOL_CAN_ISOTP, CAN_ISOTP_OPTS, &opts, sizeof(opts)) < 0) {
            ::close(fd); throw std::runtime_error("setsockopt CAN_ISOTP_OPTS failed");
        }

        struct sockaddr_can addr {};
        struct ifreq ifr {};
        std::strncpy(ifr.ifr_name, iface.c_str(), IFNAMSIZ-1);
        if (::ioctl(fd, SIOCGIFINDEX, &ifr) < 0) {
            ::close(fd); throw std::runtime_error("ioctl SIOCGIFINDEX failed");
        }
        addr.can_family = AF_CAN;
        addr.can_ifindex = ifr.ifr_ifindex;
        addr.can_addr.tp.rx_id = rx_id;
        addr.can_addr.tp.tx_id = tx_id;

        if (::bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            ::close(fd); throw std::runtime_error("bind ISO-TP failed");
        }
    }

    ssize_t send(const void* buf, size_t len) { return ::write(fd, buf, len); }
    ssize_t recv(void* buf, size_t len) { return ::read(fd, buf, len); }
};
