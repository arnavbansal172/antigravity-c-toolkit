# Network Programming & Raw Sockets in Pure C

High-performance, low-level networking requires direct interaction with the Linux kernel via non-blocking sockets, `epoll`, raw packet interfaces, and Generic Netlink.

---

## 1. High-Speed Non-Blocking I/O with `epoll`

Avoid multi-threading overhead for network I/O by running a single-threaded, event-driven reactor loop using Linux `epoll`.

### Edge-Triggered Non-Blocking Loop
```c
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>

#define MAX_EVENTS 64

int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int create_epoll_listener(uint16_t port) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) return -1;

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    set_nonblocking(server_fd);

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(port)
    };

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, SOMAXCONN) < 0) {
        close(server_fd);
        return -1;
    }

    int epoll_fd = epoll_create1(EPOLL_CLOEXEC);
    if (epoll_fd < 0) {
        close(server_fd);
        return -1;
    }

    struct epoll_event ev = {
        .events = EPOLLIN | EPOLLET, // Edge-triggered
        .data.fd = server_fd
    };
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev);

    return epoll_fd;
}
```

---

## 2. Raw Packet Sniffing & Injection (`AF_PACKET`)

To inspect raw Ethernet, CDC-NCM frames, or 802.11 monitor frames at wire speed:

```c
#include <sys/socket.h>
#include <linux/if_packet.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>

int open_raw_packet_socket(const char *iface_name) {
    int sock = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (sock < 0) return -1;

    unsigned int ifindex = if_nametoindex(iface_name);
    if (ifindex == 0) {
        close(sock);
        return -1;
    }

    struct sockaddr_ll sll = {
        .sll_family = AF_PACKET,
        .sll_protocol = htons(ETH_P_ALL),
        .sll_ifindex = (int)ifindex
    };

    if (bind(sock, (struct sockaddr *)&sll, sizeof(sll)) < 0) {
        close(sock);
        return -1;
    }

    return sock;
}
```

---

## 3. Generic Netlink (`AF_NETLINK` & `nl80211`)

Generic Netlink communicates directly with kernel subsystems (Wi-Fi `nl80211`, wireguard, taskstats) using binary structures without overhead.

### Netlink Socket Setup
```c
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>

int open_netlink_socket(int protocol, uint32_t groups) {
    int fd = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC, protocol);
    if (fd < 0) return -1;

    struct sockaddr_nl sa = {
        .nl_family = AF_NETLINK,
        .nl_groups = groups,
        .nl_pid = 0 // Let kernel assign unique PID
    };

    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        close(fd);
        return -1;
    }

    return fd;
}
```

### Safe Netlink Message Traversal (Zero-Copy)
Never access attributes with raw pointer offsets. Use kernel-verified macros:
```c
#include <linux/rtnetlink.h>

void parse_netlink_response(const uint8_t *buffer, size_t len) {
    struct nlmsghdr *nlh = (struct nlmsghdr *)buffer;

    while (NLMSG_OK(nlh, (int)len)) {
        if (nlh->nlmsg_type == NLMSG_DONE) break;
        if (nlh->nlmsg_type == NLMSG_ERROR) {
            // Handle error payload
            break;
        }

        // Process message payload
        void *payload = NLMSG_DATA(nlh);
        size_t payload_len = NLMSG_PAYLOAD(nlh, 0);

        // Advance to next netlink header
        nlh = NLMSG_NEXT(nlh, len);
    }
}
```

---

## 4. Zero-Copy Protocol Packet Parser

When processing binary network packets, map structures directly over verified bounded slices:

```c
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <arpa/inet.h>

typedef struct __attribute__((packed)) {
    uint8_t  dest_mac[6];
    uint8_t  src_mac[6];
    uint16_t ether_type;
} EthHeader;

typedef struct __attribute__((packed)) {
    uint8_t  version_ihl;
    uint8_t  tos;
    uint16_t total_length;
    uint16_t id;
    uint16_t flags_fragment_offset;
    uint8_t  ttl;
    uint8_t  protocol;
    uint16_t checksum;
    uint32_t src_ip;
    uint32_t dst_ip;
} IPv4Header;

bool dissect_ethernet_ipv4(const uint8_t *packet, size_t len, IPv4Header *out_ip) {
    if (len < sizeof(EthHeader)) return false;

    const EthHeader *eth = (const EthHeader *)packet;
    if (ntohs(eth->ether_type) != 0x0800) {
        return false; // Not IPv4
    }

    size_t ip_offset = sizeof(EthHeader);
    if (len < ip_offset + sizeof(IPv4Header)) return false;

    const IPv4Header *ip = (const IPv4Header *)(packet + ip_offset);
    uint8_t ihl = (ip->version_ihl & 0x0F) * 4;
    if (ihl < 20 || len < ip_offset + ihl) return false;

    memcpy(out_ip, ip, sizeof(IPv4Header));
    return true;
}
```
