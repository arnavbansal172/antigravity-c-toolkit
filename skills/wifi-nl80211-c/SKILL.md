---
name: wifi-nl80211-c
description: Wireless subsystem programming in pure C using Generic Netlink (nl80211), cfg80211, raw Netlink sockets, Wi-Fi interface control, frame injection, and station monitoring.
---

# Linux Wireless Subsystem (nl80211) Development in Pure C

## Core Architecture
- **Netlink Interface**: `AF_NETLINK` family with protocol `NETLINK_GENERIC`.
- **nl80211 Subsystem**: Kernel wireless driver interface defined in `<linux/nl80211.h>`.
- **Zero Scripting**: Pure C socket implementation directly interacting with the kernel or via `libnl-3` / `libnl-genl-3`.

## Operations Supported
1. **Interface Scanning**: Send `NL80211_CMD_TRIGGER_SCAN` and parse `NL80211_CMD_NEW_SCAN_RESULTS` for BSSID, SSID, RSSI, frequencies, and capabilities.
2. **Station Metrics**: Send `NL80211_CMD_GET_STATION` to retrieve bitrates, signal strengths (dBm), transmission retries, and beacon counts.
3. **Monitor Mode & Injection**: Configure monitor mode interface types with `NL80211_IFTYPE_MONITOR` and capture/inject 802.11 frames using `AF_PACKET` raw sockets with Radiotap headers.

## Build Flags
```makefile
CC ?= gcc
CFLAGS ?= -Wall -Wextra -O2 $(shell pkg-config --cflags libnl-3.0 libnl-genl-3.0)
LDFLAGS ?= $(shell pkg-config --libs libnl-3.0 libnl-genl-3.0)
```
