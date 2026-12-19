---
name: os-dev-scratch
description: Bare-metal OS development from scratch in freestanding C99/C11 and assembly (x86/ARM), custom bootloaders, GDT/IDT, paging, interrupt handling, and hardware initialization.
---

# Operating System Development from Scratch in Freestanding C

## Toolchain & Compilation
- **Freestanding Environment**: No standard C runtime library (`libc`). Use `-ffreestanding -fno-builtin -nostdlib -nostartfiles -nodefaultlibs`.
- **Target Architectures**: x86 (IA-32 / x86_64), ARMv7-A (Cortex-A9), ARMv7-R (Cortex-R4).
- **Linker Scripts**: Strict explicit memory maps (`SECTIONS` placing `.text`, `.rodata`, `.data`, and `.bss`).

## Core Subsystems
1. **Bootstrap**: Assembly entry point (`_start`), setting up stack pointer (`%esp`/`%rsp`/`sp`), clearing `.bss`, jumping to kernel `kmain()`.
2. **Descriptor Tables**: Global Descriptor Table (GDT) and Interrupt Descriptor Table (IDT).
3. **Interrupt Handling**: Programmable Interrupt Controller (PIC / APIC / GIC), ISR stubs, IRQ remapping.
4. **Memory Management**: Physical Frame Allocator (bitmap / buddy system), Virtual Memory Paging (page directory and page tables).
5. **Drivers**: UART serial console for early debugging, timer (PIT / HPET / Generic Timer).
