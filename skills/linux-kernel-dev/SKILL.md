---
name: linux-kernel-dev
description: Linux kernel module development, kbuild system, device drivers (char, block, net, USB), Netlink sockets, eBPF in pure C, and low-level kernel space engineering.
---

# Linux Kernel Development in Pure C

## Core Principles & Toolchain
- **Language**: Strictly pure C (C99/C11 standards, GNU C extensions allowed for kernel syntax).
- **Zero Scripting**: Never use Python, Node, or interpreted wrappers for kernel modules.
- **Build System**: Standard Kbuild Makefiles (`obj-m += <module_name>.o`).
- **Compiler Flags**: `-Wall -Wextra -O2 -nostdinc -isystem` via the kernel source tree.

## Standard Out-of-Tree Kbuild Makefile
```makefile
obj-m += my_driver.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

default:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
```

## Essential Subsystems
- **Char Device Drivers**: Registering major/minor numbers via `alloc_chrdev_region`, file operations (`struct file_operations`), `cdev_init`, `cdev_add`.
- **USB Device Drivers**: Matching VID/PID (`struct usb_device_id`), probe and disconnect handlers (`struct usb_driver`), URBs (`usb_alloc_urb`, `usb_submit_urb`).
- **Netlink & Generic Netlink**: Sockets with `AF_NETLINK`, `NETLINK_GENERIC`, payload crafting with `nlmsghdr`, attributes with `nlattr`.
- **eBPF & XDP**: High-speed packet filters and observability probes compiled with `clang -target bpf -O2 -c`.
- **Memory & Concurrency**: `kmalloc`/`kfree` (`GFP_KERNEL`, `GFP_ATOMIC`), spinlocks (`spin_lock_irqsave`), mutexes (`mutex_lock`).
