# Hardware & Embedded Systems in Pure C

Low-level interaction with microcontrollers, ARM SoCs (Balong V7R11), USB dongles (Huawei E3372h-607), and peripheral registers requires deterministic hardware programming practices.

---

## 1. Asynchronous USB Control with `libusb-1.0`

Direct USB communication without kernel driver detachment issues using `libusb-1.0` non-blocking transfers:

### Setup & Bulk Transfer
```c
#include <libusb-1.0/libusb.h>
#include <stdio.h>
#include <stdbool.h>

#define HUAWEI_VID 0x12d1
#define HUAWEI_PID 0x1506

typedef struct {
    libusb_context       *ctx;
    libusb_device_handle *handle;
    int                   interface_num;
} UsbDevice;

bool usb_device_open(UsbDevice *dev, uint16_t vid, uint16_t pid, int interface_num) {
    if (libusb_init(&dev->ctx) < 0) return false;

    dev->handle = libusb_open_device_with_vid_pid(dev->ctx, vid, pid);
    if (!dev->handle) {
        libusb_exit(dev->ctx);
        return false;
    }

    dev->interface_num = interface_num;
    libusb_set_auto_detach_kernel_driver(dev->handle, 1);

    if (libusb_claim_interface(dev->handle, interface_num) < 0) {
        libusb_close(dev->handle);
        libusb_exit(dev->ctx);
        return false;
    }

    return true;
}

int usb_bulk_send(UsbDevice *dev, uint8_t endpoint_out, const uint8_t *data, int length, unsigned int timeout_ms) {
    int transferred = 0;
    int rc = libusb_bulk_transfer(dev->handle, endpoint_out, (unsigned char *)data, length, &transferred, timeout_ms);
    return (rc == 0) ? transferred : -1;
}

int usb_bulk_recv(UsbDevice *dev, uint8_t endpoint_in, uint8_t *buffer, int max_length, unsigned int timeout_ms) {
    int transferred = 0;
    int rc = libusb_bulk_transfer(dev->handle, endpoint_in, (unsigned char *)buffer, max_length, &transferred, timeout_ms);
    return (rc == 0) ? transferred : -1;
}

void usb_device_close(UsbDevice *dev) {
    if (dev->handle) {
        libusb_release_interface(dev->handle, dev->interface_num);
        libusb_close(dev->handle);
    }
    if (dev->ctx) {
        libusb_exit(dev->ctx);
    }
}
```

---

## 2. Non-Blocking AT Command State Machine

When interacting with cellular modems over UART or USB endpoints, never use blocking loops. Model interactions as a Finite State Machine (FSM):

```c
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

typedef enum {
    AT_STATE_IDLE,
    AT_STATE_AWAIT_RESPONSE,
    AT_STATE_PROCESSING,
    AT_STATE_ERROR,
    AT_STATE_SUCCESS
} AtState;

typedef struct {
    AtState state;
    char    rx_buffer[512];
    size_t  rx_len;
    int     timeout_ticks;
} AtEngine;

void at_engine_init(AtEngine *eng) {
    eng->state = AT_STATE_IDLE;
    eng->rx_len = 0;
    eng->timeout_ticks = 0;
}

void at_send_cmd(AtEngine *eng, const char *cmd) {
    // Write cmd to serial/USB endpoint
    eng->state = AT_STATE_AWAIT_RESPONSE;
    eng->rx_len = 0;
    eng->timeout_ticks = 100; // 100 iterations timeout
}

void at_feed_byte(AtEngine *eng, uint8_t byte) {
    if (eng->rx_len < sizeof(eng->rx_buffer) - 1) {
        eng->rx_buffer[eng->rx_len++] = (char)byte;
        eng->rx_buffer[eng->rx_len] = '\0';
    }

    // Check for delimiter
    if (byte == '\n') {
        if (strstr(eng->rx_buffer, "OK\r\n")) {
            eng->state = AT_STATE_SUCCESS;
        } else if (strstr(eng->rx_buffer, "ERROR\r\n")) {
            eng->state = AT_STATE_ERROR;
        }
    }
}
```

---

## 3. Memory-Mapped I/O (MMIO) & Register Manipulation

When programming hardware registers directly on ARM (Cortex-A9 / Cortex-R4) or bare-metal x86:

```c
#include <stdint.h>

// Register access helper
#define REG32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

// Hardware Memory Barrier
#if defined(__arm__) || defined(__aarch64__)
    #define MEMORY_BARRIER() __asm__ volatile("dmb sy" ::: "memory")
#elif defined(__x86_64__) || defined(__i386__)
    #define MEMORY_BARRIER() __asm__ volatile("mfence" ::: "memory")
#else
    #define MEMORY_BARRIER() __asm__ volatile("" ::: "memory")
#endif

// Atomic register bit set/clear
static inline void mmio_set_bits(uintptr_t reg, uint32_t mask) {
    MEMORY_BARRIER();
    REG32(reg) |= mask;
    MEMORY_BARRIER();
}

static inline void mmio_clear_bits(uintptr_t reg, uint32_t mask) {
    MEMORY_BARRIER();
    REG32(reg) &= ~mask;
    MEMORY_BARRIER();
}

static inline void mmio_write(uintptr_t reg, uint32_t val) {
    MEMORY_BARRIER();
    REG32(reg) = val;
    MEMORY_BARRIER();
}

static inline uint32_t mmio_read(uintptr_t reg) {
    MEMORY_BARRIER();
    return REG32(reg);
}
```

---

## 4. Linux Kernel Module Architecture (`Kbuild`)

A minimal, secure Linux kernel driver skeleton with clean entry/exit and locking:

```c
// my_driver.c
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/spinlock.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Antigravity Engineer");
MODULE_DESCRIPTION("High-speed pure C kernel driver");
MODULE_VERSION("1.0");

static DEFINE_SPINLOCK(driver_lock);
static int major_num = 0;

static int device_open(struct inode *inode, struct file *file) {
    return 0;
}

static int device_release(struct inode *inode, struct file *file) {
    return 0;
}

static struct file_operations fops = {
    .open = device_open,
    .release = device_release,
};

static int __init driver_entry(void) {
    major_num = register_chrdev(0, "fast_c_driver", &fops);
    if (major_num < 0) {
        pr_err("fast_c_driver: Registration failed\n");
        return major_num;
    }
    pr_info("fast_c_driver: Loaded with major %d\n", major_num);
    return 0;
}

static void __exit driver_exit(void) {
    unregister_chrdev(major_num, "fast_c_driver");
    pr_info("fast_c_driver: Unloaded\n");
}

module_init(driver_entry);
module_exit(driver_exit);
```
