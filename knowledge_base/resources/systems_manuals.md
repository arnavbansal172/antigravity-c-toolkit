# High-Assurance Systems C Manuals, Kernel Guides & Reference Architectures

## Purpose & Scope
This compendium aggregates foundational systems programming manuals, kernel engineering guidelines, concurrency theory, formal verification paradigms, and memory-hardened pure C reference architectures. These references guide the design of deterministic, zero-heap, crash-resilient C99/C11 systems engineered for 24/7 host operation on battery-less mains power.

---

## 1. Network & Systems Programming Manuals

### 1.1 Beej's Guide to Network Programming
- **Author**: Brian "Beej Jorgensen" Hall (Open Access / Public Domain / Creative Commons).
- **Core Systems Concepts**:
  - **Socket Descriptors & Address Structures**: `struct sockaddr_in`, `struct sockaddr_in6`, and `struct sockaddr_storage` for IPv4/IPv6 dual-stack neutrality. Address resolution via `getaddrinfo(3)` with `AF_UNSPEC` and `AI_PASSIVE`.
  - **Non-Blocking I/O**: Transitioning socket file descriptors into non-blocking mode via `fcntl(fd, F_SETFL, O_NONBLOCK)`.
  - **I/O Multiplexing**:
    - High-throughput event loops using Linux `epoll` (`epoll_create1(EPOLL_CLOEXEC)`, `epoll_ctl(2)`, `epoll_wait(2)`).
    - Edge-triggered (`EPOLLET`) vs Level-triggered modes; handling `EAGAIN` / `EWOULDBLOCK` during non-blocking socket drains.
  - **Raw Sockets & Packet Sniffing**: Utilizing `socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL))` to inspect raw Ethernet frames, IP headers, and TCP/UDP byte layouts directly without transport-layer kernel filtering.

### 1.2 Beej's Guide to C Programming
- **Pointers & Memory Architecture**: Strict pointer arithmetic, void pointers as generic addresses, memory alignment constraints, and struct padding rules.
- **Explicit Layouts**: Bitfields, union types for binary protocol decoding, fixed-width integer types (`uint8_t`, `uint16_t`, `uint32_t`, `uint64_t` from `<stdint.h>`).
- **Standard Library Discipline**: Strict avoidance of unsafe buffer-manipulating routines (`gets`, `strcpy`, `strcat`, `sprintf`, `scanf`). Replacement with bounded alternatives and length-prefixed slice types.

---

## 2. Linux Kernel Module & Low-Level Driver Engineering

### 2.1 The Linux Kernel Module Programming Guide (LKMPG)
- **Primary Source**: Open-source kernel documentation maintained by Peter Jay Salzman, Michael Burian, and Ori Pomerantz.
- **Core Architecture**:
  - **Kbuild System**: Out-of-tree module compilation using standard `Makefile` with `obj-m += module.o` invoking `$(MAKE) -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules`.
  - **Module Lifecycle**: `init_module()` / `module_init()` macro macro-expanding to `.init.text` section, and `cleanup_module()` / `module_exit()` for resource teardown.
  - **Character Device Drivers**: Dynamic major/minor allocation via `alloc_chrdev_region()`, `cdev_init()`, and implementation of `struct file_operations` (`.read`, `.write`, `.open`, `.release`, `.unlocked_ioctl`).
  - **Memory in Kernel Space**: `kmalloc()` with `GFP_KERNEL` (blocking) vs `GFP_ATOMIC` (interrupt context); `vmalloc()` for non-contiguous large buffers.
  - **Safe User-Kernel Data Transfer**: Mandatory use of `copy_to_user()` and `copy_from_user()` to prevent invalid memory dereferences across address space boundaries.

### 2.2 Linux Netlink & eBPF Subsystems
- **Generic Netlink (`AF_NETLINK`)**:
  - High-throughput asynchronous communication between kernel subsystems and user-space daemons.
  - Netlink packet layout: `struct nlmsghdr` followed by family-specific headers and Netlink attributes (`struct nlattr`).
  - Application in wireless configuration (`nl80211` / `cfg80211`) and audit logging (`auditd` netlink socket `NETLINK_AUDIT`).
- **Extended Berkeley Packet Filter (eBPF)**:
  - In-kernel virtual machine executing sandboxed bytecode at socket layer (XDP - eXpress Data Path) and kernel tracepoints.
  - Zero-overhead network packet filtering, DDoS mitigation, and syscall tracing without kernel recompilation.

---

## 3. Systems Design & Crash Resilience: OSTEP

### 3.1 Operating Systems: Three Easy Pieces (OSTEP)
- **Authors**: Remzi H. Arpaci-Dusseau and Andrea C. Arpaci-Dusseau (University of Wisconsin-Madison).
- **Three Core Pillars**:
  1. **Virtualization**: CPU scheduling, page tables, multi-level paging, Translation Lookaside Buffers (TLB), and virtual memory protection.
  2. **Concurrency**: Critical sections, race conditions, atomic operations (`compare-and-swap`), mutual exclusion locks, condition variables, and producer-consumer queue architectures.
  3. **Persistence**: I/O devices, hard disks, solid-state drives, file system layouts, directory hierarchies, and crash consistency.

### 3.2 Crash Consistency & Write-Ahead Logging (WAL)
- **The Crash Consistency Problem**: Abrupt power loss between writing data blocks, inode updates, and bitmap allocations leaves file systems in an inconsistent or corrupted state.
- **Write-Ahead Logging (Journaling)**:
  - *TxBegin*: Log record describing planned changes.
  - *Data & Metadata Journaling*: Writing the actual data blocks into the sequential journal log.
  - *TxEnd / Commit*: Checksummed commit record written and flushed to physical media.
  - *Checkpointing*: Updating the in-place database or file structures on disk.
  - *Recovery Protocol*: On reboot following power cutoff, the recovery daemon scans the journal: committed transactions are replayed (*redo*); uncommitted transactions are cleanly discarded.
- **Power-Safe Atomic Persistence in Pure C**:
  ```c
  /* Atomic Write-Rename Pattern for Battery-Less Mains Operation */
  int atomic_commit(const char *target_path, const void *data, size_t len) {
      char temp_path[512];
      snprintf(temp_path, sizeof(temp_path), "%s.tmp.%d", target_path, (int)getpid());
      
      int fd = open(temp_path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
      if (fd < 0) return -1;
      
      ssize_t written = write(fd, data, len);
      if (written != (ssize_t)len) { close(fd); unlink(temp_path); return -1; }
      
      /* Force physical write to NVMe platter/NAND */
      if (fsync(fd) != 0) { close(fd); unlink(temp_path); return -1; }
      if (close(fd) != 0) { unlink(temp_path); return -1; }
      
      /* Atomic directory metadata update */
      if (rename(temp_path, target_path) != 0) { unlink(temp_path); return -1; }
      
      /* Fsync parent directory to persist directory entry */
      int dir_fd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
      if (dir_fd >= 0) { fsync(dir_fd); close(dir_fd); }
      return 0;
  }
  ```

---

## 4. Coding Standards: SEI CERT C & MISRA C:2012/2023

### 4.1 SEI CERT C Coding Standard
- **STR (Strings)**:
  - *STR31-C*: Guarantee that storage for strings has sufficient space for character data and null-terminator.
  - *STR32-C*: Do not pass non-null-terminated character sequences to functions expecting C strings.
  - *Mitigation*: Replace raw C strings with `ByteSlice { const uint8_t *data; size_t length; }`.
- **MEM (Memory)**:
  - *MEM30-C*: Do not access freed memory (eliminate Use After Free).
  - *MEM31-C*: Free dynamically allocated memory when no longer needed (eliminate leaks).
  - *MEM35-C*: Allocate sufficient memory for an object.
  - *Mitigation*: Zero runtime dynamic heap allocation (`malloc`/`free`) in network packet loops; bump-pointer Arena allocators with unified monotonic lifecycle.
- **INT (Integers)**:
  - *INT30-C*: Ensure that unsigned integer operations do not wrap.
  - *INT32-C*: Ensure that signed integer operations do not result in overflow (Undefined Behavior).
  - *Mitigation*: Arithmetic bounds checking via `__builtin_add_overflow()`, `__builtin_mul_overflow()`.
- **FIO (File I/O)**:
  - *FIO13-C*: Never store sensitive information unencrypted in temporary files.
  - *FIO42-C*: Close files when they are no longer needed.

### 4.2 MISRA C:2012 / MISRA C:2023 Guidelines
- **Rule 10.x**: Strict Type Checking; operands of essential type must not undergo implicit conversions.
- **Rule 11.x**: Pointer Type Conversions; conversions between pointer to object and integer types prohibited (except hardware MMIO registers).
- **Rule 17.2**: Functions shall not call themselves, either directly or indirectly (absolute ban on recursion, preventing call stack exhaustion).
- **Rule 21.3**: The memory allocation and deallocation functions of `<stdlib.h>` (`malloc`, `calloc`, `realloc`, `free`) shall not be used.

---

## 5. High-Assurance Reference Architectures

### 5.1 seL4 Microkernel
- **Formal Verification**: The world’s first operating system kernel with an end-to-end mathematical machine-checked proof of functional correctness in Isabelle/HOL.
- **Guarantees**:
  - Proof that implementation strictly adheres to the high-level formal specification.
  - Mathematical proof of absence of buffer overflows, null pointer dereferences, use-after-free, memory leaks, and arithmetic overflows.
  - Enforced isolation: Capability-based access control where threads can access objects only if holding an unforgeable capability token.
- **Architectural Principle**: Microkernel design containing only ~10,000 lines of highly audited pure C, relegating device drivers, file systems, and network stacks to isolated user-space processes.

### 5.2 Musl libc
- **Design Philosophy**: Clean, lightweight, standards-compliant implementation of the C standard library and POSIX specifications.
- **Memory Safety & Simplicity**:
  - Predictable internal memory layouts with zero hidden allocations.
  - Thread-safety across all re-entrant primitives.
  - Clean static linking capability allowing single-binary, zero-dependency deployments.

### 5.3 OpenBSD Memory Primitives
OpenBSD pioneers defensive operating system memory primitives:
- `strlcpy(dest, src, size)` & `strlcat(dest, src, size)`: Bounds-safe string copying and concatenation guaranteeing NUL-termination and reporting truncation.
- `explicit_bzero(buf, len)`: Constant-time memory scrubbing guaranteed not to be removed by optimizing compiler dead-store elimination passes.
- `reallocarray(ptr, nmemb, size)`: Memory reallocation with built-in integer multiplication overflow detection (`nmemb * size > SIZE_MAX`).
- `arc4random_buf(buf, nbytes)`: High-quality cryptographic randomness sourced from kernel ChaCha20 entropy pools without requiring `/dev/urandom` file descriptor management.

### 5.4 BearSSL & mbedTLS
- **BearSSL Philosophy**: Ultra-compact, constant-time implementation of the TLS 1.2 / TLS 1.3 protocols written in pure C99.
- **Defensive Guarantees**:
  - Zero dynamic heap allocation: All memory allocated in caller-provided buffers.
  - Constant-time big-integer arithmetic eliminating timing side-channel attacks on RSA and ECC private keys.
  - Independent, auditable cryptographic primitives (AES-GCM, ChaCha20-Poly1305, SHA-2, Curve25519).

### 5.5 SQLite Virtual Database Engine (VDBE) & WAL
- **Zero-Heap VDBE Engine**: Register-based virtual machine executing bytecode instructions operating on fixed-size page buffers.
- **Write-Ahead Logging Architecture**:
  - Append-only WAL file (`database.db-wal`) receiving all write transactions.
  - Reader processes read unmodified pages from main DB and recent pages from WAL without read-write blocking.
  - Periodic checkpointing flushes dirty pages from WAL back to main database file using `fsync` boundaries.
