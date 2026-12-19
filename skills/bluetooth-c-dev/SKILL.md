---
name: bluetooth-c-dev
description: Linux BlueZ and pure C Bluetooth engineering using AF_BLUETOOTH, HCI, L2CAP, and RFCOMM sockets without external high-level runtimes.
---

# Linux Bluetooth Development in Pure C

## Core Protocols & Sockets
- **Socket Domain**: `AF_BLUETOOTH`.
- **HCI (Host Controller Interface)**: Raw sockets `socket(AF_BLUETOOTH, SOCK_RAW, BTPROTO_HCI)` for adapter scanning, device discovery, and inquiry.
- **L2CAP (Logical Link Control and Adaptation Protocol)**: `socket(AF_BLUETOOTH, SOCK_SEQPACKET, BTPROTO_L2CAP)` for low-level connection-oriented data transfer.
- **RFCOMM (Radio Frequency Communication)**: `socket(AF_BLUETOOTH, SOCK_STREAM, BTPROTO_RFCOMM)` for serial-port emulation over Bluetooth.

## Standard Setup & Headers
Include `<bluetooth/bluetooth.h>`, `<bluetooth/hci.h>`, `<bluetooth/hci_lib.h>`, `<bluetooth/rfcomm.h>`.
Compile with `-lbluetooth`:
```makefile
CC ?= gcc
CFLAGS ?= -Wall -Wextra -O2
LDFLAGS ?= -lbluetooth

all: bt_tool

bt_tool: bt_tool.c
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f bt_tool
```

## Best Practices
- Non-blocking I/O with `epoll` or `select` for handling simultaneous connection events.
- Graceful adapter release: Close raw HCI sockets promptly to avoid locking adapter interface `hci0`.
